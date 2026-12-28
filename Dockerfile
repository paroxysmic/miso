FROM alpine:3@sha256:deacde40308b959536d03736c06b3d40e090189155a25fe244ec5c606cf9dc2e AS build
RUN apk add --no-cache build-base
WORKDIR /src
COPY makefile ./
COPY include/ include/
COPY src/ src/
ARG MISO_VERSION=dev
RUN make main LDLIBS="-static -lm"

FROM busybox:stable-musl@sha256:3c6ae8008e2c2eedd141725c30b20d9c36b026eb796688f88205845ef17aa213
COPY --from=build --chmod=0555 /src/main /usr/local/bin/miso
USER 65532:65532
ENTRYPOINT ["/usr/local/bin/miso"]
