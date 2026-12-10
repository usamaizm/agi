#!/bin/sh
set -eu

test_binary="${1:-./tests/test_pqc_quic_tls}"
tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM

openssl genpkey -algorithm ML-DSA-65 -out "$tmp_dir/pq.key"
openssl req -x509 -new -key "$tmp_dir/pq.key" \
    -out "$tmp_dir/pq.crt" -subj "/CN=agi-test" -days 2

openssl genpkey -algorithm RSA -pkeyopt rsa_keygen_bits:2048 \
    -out "$tmp_dir/classical.key"
openssl req -x509 -new -key "$tmp_dir/classical.key" \
    -out "$tmp_dir/classical.crt" -subj "/CN=classical-test" -days 2

"$test_binary" "$tmp_dir/pq.crt" "$tmp_dir/pq.key" "$tmp_dir/pq.crt" \
    "$tmp_dir/classical.crt" "$tmp_dir/classical.key" "$tmp_dir/classical.crt"
