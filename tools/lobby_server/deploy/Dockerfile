# Example (not built yet). From tools/lobby_server:
#   docker build -f deploy/Dockerfile -t s3lobby .
#   docker run --init -v s3lobby:/data -p 3344:3344 -p 3345:3345 -p 3346:3346 s3lobby
# with s3lobby.json in the volume, where the server also keeps its key and the accounts. Behind Docker's address translation the server may see one
# address for all players: then use --network host, or the limits per address hit everybody.
FROM golang:1.27 AS build
WORKDIR /src
COPY . .
RUN CGO_ENABLED=0 go build -trimpath -ldflags "-s -w" -o /s3lobby ./cmd/s3lobby && mkdir /data

FROM scratch
COPY --from=build /s3lobby /s3lobby
COPY --from=build --chown=65532:65532 /data /data
USER 65532
VOLUME /data
ENTRYPOINT ["/s3lobby", "-config", "/data/s3lobby.json"]
