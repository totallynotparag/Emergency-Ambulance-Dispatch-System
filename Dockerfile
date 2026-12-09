FROM ubuntu:24.04 AS build
RUN apt-get update && apt-get install -y --no-install-recommends g++ cmake git libasio-dev libsqlite3-dev ca-certificates && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY include include
COPY server server
RUN cmake -S server -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j2
FROM ubuntu:24.04
RUN apt-get update && apt-get install -y --no-install-recommends libsqlite3-0 && rm -rf /var/lib/apt/lists/* && useradd -m app
COPY --from=build /src/build/dispatch_api /usr/local/bin/
COPY server-ui.html /home/app/server-ui.html
USER app
WORKDIR /home/app
EXPOSE 8080
CMD ["dispatch_api"]
