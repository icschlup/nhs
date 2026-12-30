#!/bin/sh
set -eu
cd "$(dirname "$0")"
docker build --platform linux/amd64 -f Dockerfile.test -t nhs-pty-test:local .
docker run --rm --platform linux/amd64 --network none --read-only --tmpfs /tmp \
  --cap-drop ALL --cap-add SETUID --cap-add SETGID --security-opt=no-new-privileges \
  --memory=384m --cpus=1 nhs-pty-test:local
