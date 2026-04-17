#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "../common/httplib.h"
#include "../common/json.hpp"

using json = nlohmann::json;

static std::string read_file(const std::string &path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Nao foi possivel abrir o arquivo: " + path);
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

static void print_usage(const char *prog) {
    std::cout << "Uso:\n"
              << "  " << prog << " <arquivo.txt> [url_do_mestre]\n\n"
              << "Exemplos:\n"
              << "  " << prog << " palavras.txt\n"
              << "  " << prog << " palavras.txt http://localhost:8080/processar\n";
}

static bool parse_url(const std::string &url, std::string &scheme, std::string &host, int &port, std::string &path) {
    const std::string http_prefix = "http://";
    const std::string https_prefix = "https://";

    std::string remainder;
    if (url.rfind(http_prefix, 0) == 0) {
        scheme = "http";
        remainder = url.substr(http_prefix.size());
        port = 80;
    } else if (url.rfind(https_prefix, 0) == 0) {
        scheme = "https";
        remainder = url.substr(https_prefix.size());
        port = 443;
    } else {
        return false;
    }

    const auto slash_pos = remainder.find('/');
    std::string host_port = slash_pos == std::string::npos ? remainder : remainder.substr(0, slash_pos);
    path = slash_pos == std::string::npos ? "/processar" : remainder.substr(slash_pos);

    const auto colon_pos = host_port.find(':');
    if (colon_pos == std::string::npos) {
        host = host_port;
    } else {
        host = host_port.substr(0, colon_pos);
        port = std::stoi(host_port.substr(colon_pos + 1));
    }

    return !host.empty() && !path.empty();
}

int main(int argc, char **argv) {
    if (argc < 2 || argc > 3) {
        print_usage(argv[0]);
        return 1;
    }

    const std::string file_path = argv[1];
    const std::string url = argc == 3 ? argv[2] : "http://localhost:8080/processar";

    try {
        std::string content = read_file(file_path);
        if (content.empty()) {
            std::cerr << "Erro: o arquivo esta vazio.\n";
            return 1;
        }

        std::string scheme, host, path;
        int port = 0;
        if (!parse_url(url, scheme, host, port, path)) {
            std::cerr << "Erro: URL invalida: " << url << "\n";
            return 1;
        }

        if (scheme == "https") {
            std::cerr << "Erro: cliente compilado sem suporte HTTPS. Use uma URL http://.\n";
            return 1;
        }

        httplib::Client cli(host, port);
        cli.set_connection_timeout(5, 0);
        cli.set_read_timeout(20, 0);
        cli.set_write_timeout(20, 0);

        httplib::UploadFormDataItems items = {
            {"arquivo", content, file_path, "text/plain"},
            {"texto", content, "", "text/plain"}
        };

        auto res = cli.Post(path.c_str(), items);
        if (!res) {
            std::cerr << "Erro: nao foi possivel conectar ao mestre em " << url << "\n";
            return 1;
        }

        std::cout << "Status HTTP: " << res->status << "\n";

        try {
            auto body_json = json::parse(res->body);
            std::cout << body_json.dump(2) << "\n";
        } catch (...) {
            std::cout << res->body << "\n";
        }

        return (res->status >= 200 && res->status < 300) ? 0 : 1;
    } catch (const std::exception &e) {
        std::cerr << "Erro: " << e.what() << "\n";
        return 1;
    }
}
