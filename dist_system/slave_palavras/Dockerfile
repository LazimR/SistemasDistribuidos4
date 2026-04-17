FROM gcc:13

WORKDIR /app
COPY slave_palavras /app/slave_palavras
COPY common /app/common

RUN g++ -std=c++17 -pthread /app/slave_palavras/main.cpp -I/app/common -o /app/slave_palavras_server

EXPOSE 8081
CMD ["/app/slave_palavras_server"]
