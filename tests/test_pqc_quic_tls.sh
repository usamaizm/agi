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

mkdir "$tmp_dir/newcerts"
: > "$tmp_dir/index.txt"
printf '1000\n' > "$tmp_dir/serial"
printf '1000\n' > "$tmp_dir/crlnumber"
cat > "$tmp_dir/ca.cnf" <<EOF
[ ca ]
default_ca = CA_default
[ CA_default ]
database = $tmp_dir/index.txt
new_certs_dir = $tmp_dir/newcerts
certificate = $tmp_dir/pq.crt
private_key = $tmp_dir/pq.key
serial = $tmp_dir/serial
crlnumber = $tmp_dir/crlnumber
default_md = sha256
default_crl_days = 1
policy = policy_any
[ policy_any ]
commonName = supplied
EOF
openssl ca -gencrl -config "$tmp_dir/ca.cnf" -out "$tmp_dir/pq.crl" -batch
# Generate a correctly signed CRL whose nextUpdate is immediate/past by the\n# time it is loaded. This exercises the startup freshness gate, not parsing.\nopenssl ca -gencrl -config "$tmp_dir/ca.cnf" -crldays 0 \\\n    -out "$tmp_dir/expired.crl" -batch

"$test_binary" "$tmp_dir/pq.crt" "$tmp_dir/pq.key" "$tmp_dir/pq.crt" \
    "$tmp_dir/classical.crt" "$tmp_dir/classical.key" "$tmp_dir/classical.crt" \
    "$tmp_dir/pq.crl" "$tmp_dir/expired.crl"
