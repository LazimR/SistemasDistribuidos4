#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "../common/httplib.h"
#include "../common/json.hpp"

using json = nlohmann::json;

static std::vector<std::string> split_lines(const std::string &text) {
    std::vector<std::string> words;
    std::istringstream iss(text);
    std::string line;

    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (!line.empty()) {
            words.push_back(line);
        }
    }
    return words;
}

int main() {
    httplib::Server server;

    server.Get("/health", [](const httplib::Request &, httplib::Response &res) {
        res.set_content(json({{"status", "ok"}, {"service", "slave_tamanho"}}).dump(2), "application/json");
    });

    server.Post("/tamanho", [](const httplib::Request &req, httplib::Response &res) {
        try {
            auto body = json::parse(req.body);
            if (!body.contains("text") || !body["text"].is_string()) {
                res.status = 400;
                res.set_content(json({{"error", "Campo 'text' é obrigatório."}}).dump(2), "application/json");
                return;
            }

            std::string text = body["text"].get<std::string>();
            auto words = split_lines(text);

            if (words.empty()) {
                res.status = 400;
                res.set_content(json({{"error", "Nenhuma palavra encontrada no texto."}}).dump(2), "application/json");
                return;
            }

            std::string shortest = words.front();
            std::string longest = words.front();

            for (const auto &word : words) {
                if (word.size() < shortest.size()) {
                    shortest = word;
                }
                if (word.size() > longest.size()) {
                    longest = word;
                }
            }

            json response = {
                {"palavra_mais_curta", shortest},
                {"palavra_mais_longa", longest}
            };

            res.set_content(response.dump(2), "application/json");
        } catch (const std::exception &e) {
            res.status = 400;
            res.set_content(json({{"error", std::string("JSON inválido: ") + e.what()}}).dump(2), "application/json");
        }
    });

    std::cout << "Slave tamanho rodando na porta 8082..." << std::endl;
    server.listen("0.0.0.0", 8082);
    return 0;
}
