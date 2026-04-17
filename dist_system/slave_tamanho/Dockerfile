FROM gcc:13

WORKDIR /app
COPY slave_tamanho /app/slave_tamanho
COPY common /app/common

RUN g++ -std=c++17 -pthread /app/slave_tamanho/main.cpp -I/app/common -o /app/slave_tamanho_server

EXPOSE 8082
CMD ["/app/slave_tamanho_server"]
