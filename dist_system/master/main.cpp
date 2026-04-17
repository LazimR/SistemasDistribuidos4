#include <algorithm>
#include <cstdlib>
#include <future>
#include <iostream>
#include <string>

#include "../common/httplib.h"
#include "../common/json.hpp"

using json = nlohmann::json;

struct SlaveResult {
    bool ok{false};
    json data;
    std::string error;
};

static std::string get_env_or_default(const char *key, const std::string &default_value) {
    const char *value = std::getenv(key);
    return value ? std::string(value) : default_value;
}

static int get_env_or_default_int(const char *key, int default_value) {
    const char *value = std::getenv(key);
    return value ? std::stoi(value) : default_value;
}

static std::string trim(const std::string &s) {
    const auto start = s.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    const auto end = s.find_last_not_of(" \t\n\r");
    return s.substr(start, end - start + 1);
}

static std::string extract_text_from_request(const httplib::Request &req) {
    if (req.is_multipart_form_data()) {
        if (req.form.has_file("arquivo")) {
            return req.form.get_file("arquivo").content;
        }
        if (req.form.has_file("file")) {
            return req.form.get_file("file").content;
        }
        if (req.form.has_field("texto")) {
            return req.form.get_field("texto");
        }
        if (req.form.has_field("text")) {
            return req.form.get_field("text");
        }
    }

    if (!req.body.empty()) {
        try {
            auto body_json = json::parse(req.body);
            if (body_json.contains("texto") && body_json["texto"].is_string()) {
                return body_json["texto"].get<std::string>();
            }
            if (body_json.contains("text") && body_json["text"].is_string()) {
                return body_json["text"].get<std::string>();
            }
        } catch (...) {
            return req.body;
        }
    }

    return "";
}

static bool check_health(const std::string &host, int port) {
    httplib::Client cli(host, port);
    cli.set_connection_timeout(2, 0);
    cli.set_read_timeout(2, 0);
    cli.set_write_timeout(2, 0);

    if (auto res = cli.Get("/health")) {
        return res->status == 200;
    }
    return false;
}

static SlaveResult call_slave(const std::string &host, int port, const std::string &endpoint, const std::string &text) {
    SlaveResult result;

    if (!check_health(host, port)) {
        result.error = "Escravo indisponível em " + host + ":" + std::to_string(port);
        return result;
    }

    httplib::Client cli(host, port);
    cli.set_connection_timeout(5, 0);
    cli.set_read_timeout(10, 0);
    cli.set_write_timeout(10, 0);

    json payload = {{"text", text}};

    auto res = cli.Post(endpoint.c_str(), payload.dump(), "application/json");
    if (!res) {
        result.error = "Falha ao conectar com " + host + ":" + std::to_string(port) + endpoint;
        return result;
    }

    if (res->status != 200) {
        result.error = "Escravo retornou status " + std::to_string(res->status) + " em " + endpoint + ": " + res->body;
        return result;
    }

    try {
        result.data = json::parse(res->body);
        result.ok = true;
    } catch (const std::exception &e) {
        result.error = std::string("Resposta JSON inválida do escravo: ") + e.what();
    }

    return result;
}

static void handle_analysis_request(const httplib::Request &req, httplib::Response &res,
                                    const std::string &slave1_host, int slave1_port,
                                    const std::string &slave2_host, int slave2_port) {
    const std::string text = trim(extract_text_from_request(req));

    if (text.empty()) {
        res.status = 400;
        res.set_content(json({{"status", "error"}, {"error", "Nenhum texto ou arquivo recebido."}}).dump(2),
                        "application/json");
        return;
    }

    auto future_palavras = std::async(std::launch::async, [&]() {
        return call_slave(slave1_host, slave1_port, "/palavras", text);
    });

    auto future_tamanho = std::async(std::launch::async, [&]() {
        return call_slave(slave2_host, slave2_port, "/tamanho", text);
    });

    SlaveResult palavras_result = future_palavras.get();
    SlaveResult tamanho_result = future_tamanho.get();

    if (!palavras_result.ok || !tamanho_result.ok) {
        json error_response = {{"status", "error"}, {"errors", json::array()}};
        if (!palavras_result.ok) error_response["errors"].push_back(palavras_result.error);
        if (!tamanho_result.ok) error_response["errors"].push_back(tamanho_result.error);
        res.status = 503;
        res.set_content(error_response.dump(2), "application/json");
        return;
    }

    json consolidated = {
        {"status", "success"},
        {"resultado", {
            {"total_palavras", palavras_result.data.value("total_palavras", 0)},
            {"palavras_unicas", palavras_result.data.value("palavras_unicas", 0)},
            {"palavra_mais_curta", tamanho_result.data.value("palavra_mais_curta", "")},
            {"palavra_mais_longa", tamanho_result.data.value("palavra_mais_longa", "")}
        }}
    };

    res.set_content(consolidated.dump(2), "application/json");
}

int main() {
    const std::string slave1_host = get_env_or_default("SLAVE_PALAVRAS_HOST", "slave_palavras");
    const int slave1_port = get_env_or_default_int("SLAVE_PALAVRAS_PORT", 8081);
    const std::string slave2_host = get_env_or_default("SLAVE_TAMANHO_HOST", "slave_tamanho");
    const int slave2_port = get_env_or_default_int("SLAVE_TAMANHO_PORT", 8082);

    httplib::Server server;

    server.Get("/health", [](const httplib::Request &, httplib::Response &res) {
        json response = {{"status", "ok"}, {"service", "master"}};
        res.set_content(response.dump(2), "application/json");
    });

    auto handler = [=](const httplib::Request &req, httplib::Response &res) {
        handle_analysis_request(req, res, slave1_host, slave1_port, slave2_host, slave2_port);
    };

    server.Post("/analisar", handler);
    server.Post("/processar", handler);

    std::cout << "Master rodando na porta 8080..." << std::endl;
    server.listen("0.0.0.0", 8080);
    return 0;
}
