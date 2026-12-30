# Step 1: compile the program and run the tests.
FROM gcc:13 AS build
WORKDIR /src
COPY *.h *.cpp ./
RUN g++ -std=c++17 -O2 tests.cpp -o tests && ./tests
RUN g++ -std=c++17 -O2 -static server.cpp -o server

# Step 2: a small image with only the finished program.
FROM debian:bookworm-slim
RUN useradd --create-home minikv && mkdir /data && chown minikv /data
COPY --from=build /src/server /usr/local/bin/server
USER minikv
WORKDIR /data
VOLUME /data
EXPOSE 6380
CMD ["server", "6380", "1000", "0.0.0.0"]
