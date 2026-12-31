FROM ubuntu:24.04 AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
    g++ make pkg-config protobuf-compiler protobuf-compiler-grpc libprotobuf-dev libgrpc++-dev
WORKDIR /src
COPY proto proto
COPY engine engine
RUN make -C engine engine-server

FROM ubuntu:24.04
RUN apt-get update && apt-get install -y --no-install-recommends libgrpc++1.51t64 \
    && rm -rf /var/lib/apt/lists/*
COPY --from=build /src/engine/engine-server /usr/local/bin/engine-server
RUN useradd --no-create-home app && install -d -o app -g app /data
USER app
WORKDIR /data
CMD ["engine-server", "0.0.0.0:50051", "/data/engine.journal"]
