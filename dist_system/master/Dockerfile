FROM gcc:13

WORKDIR /app
COPY master /app/master
COPY common /app/common

RUN g++ -std=c++17 -pthread /app/master/main.cpp -I/app/common -o /app/master_server

EXPOSE 8080
CMD ["/app/master_server"]
