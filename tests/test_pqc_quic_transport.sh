#!/bin/sh
set -eu

binary="${1:-./tests/test_pqc_quic_transport}"
identity_test="${2:-./tests/test_pqc_identity_policy}"
tmp_dir="$(mktemp -d)"
port=$((42000 + ($$ % 18000)))
server_pid=
cleanup() {
    if [ -n "$server_pid" ]; then
        kill "$server_pid" 2>/dev/null || true
        wait "$server_pid" 2>/dev/null || true
    fi
    rm -rf "$tmp_dir"
}
trap cleanup EXIT HUP INT TERM

openssl genpkey -algorithm ML-DSA-65 -out "$tmp_dir/ca.key"
openssl req -x509 -new -key "$tmp_dir/ca.key" -out "$tmp_dir/ca.crt" \
    -subj "/CN=AGI PQ Test Root" -days 2 \
    -addext "basicConstraints=critical,CA:TRUE" \
    -addext "keyUsage=critical,keyCertSign,cRLSign"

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
certificate = $tmp_dir/ca.crt
private_key = $tmp_dir/ca.key
serial = $tmp_dir/serial
crlnumber = $tmp_dir/crlnumber
default_md = sha256
default_crl_days = 1
policy = policy_any
x509_extensions = server_cert
[ policy_any ]
commonName = supplied
[ server_cert ]
basicConstraints=critical,CA:FALSE
keyUsage=critical,digitalSignature
subjectAltName=DNS:agi-server.test,URI:spiffe://agi/node/node.server,URI:spiffe://agi/endpoint/node.server.core,URI:spiffe://agi/tenant/tenant.alpha,URI:spiffe://agi/capability/message.reply
[ client_cert ]
basicConstraints=critical,CA:FALSE
keyUsage=critical,digitalSignature
subjectAltName=URI:spiffe://agi/node/node.client,URI:spiffe://agi/endpoint/node.client.memory,URI:spiffe://agi/endpoint/node.client.reasoning,URI:spiffe://agi/tenant/tenant.alpha,URI:spiffe://agi/capability/message.invoke,URI:spiffe://agi/capability/memory.read
[ revoked_client_cert ]
basicConstraints=critical,CA:FALSE
keyUsage=critical,digitalSignature
subjectAltName=URI:spiffe://agi/node/node.revoked,URI:spiffe://agi/endpoint/node.revoked.memory,URI:spiffe://agi/tenant/tenant.alpha,URI:spiffe://agi/capability/message.invoke
EOF

openssl genpkey -algorithm ML-DSA-65 -out "$tmp_dir/server.key"
openssl req -new -key "$tmp_dir/server.key" -out "$tmp_dir/server.csr" \
    -subj "/CN=agi-server.test"
printf '%s\n' \
    "basicConstraints=critical,CA:FALSE" \
    "keyUsage=critical,digitalSignature" \
    "subjectAltName=DNS:agi-server.test,URI:spiffe://agi/node/node.server,URI:spiffe://agi/endpoint/node.server.core,URI:spiffe://agi/tenant/tenant.alpha,URI:spiffe://agi/capability/message.reply" > "$tmp_dir/server.ext"
openssl ca -batch -config "$tmp_dir/ca.cnf" -extensions server_cert \
    -in "$tmp_dir/server.csr" -out "$tmp_dir/server.crt" -days 2
cat "$tmp_dir/server.crt" "$tmp_dir/ca.crt" > "$tmp_dir/server-chain.pem"

"$binary" no-crl "$port" "$tmp_dir/server-chain.pem" \
    "$tmp_dir/server.key" "$tmp_dir/ca.crt"

openssl genpkey -algorithm ML-DSA-65 -out "$tmp_dir/client.key"
openssl req -new -key "$tmp_dir/client.key" -out "$tmp_dir/client.csr" \
    -subj "/CN=agi-client"
printf '%s\n' \
    "basicConstraints=critical,CA:FALSE" \
    "keyUsage=critical,digitalSignature" \
    "subjectAltName=URI:spiffe://agi/node/node.client,URI:spiffe://agi/endpoint/node.client.memory,URI:spiffe://agi/endpoint/node.client.reasoning,URI:spiffe://agi/tenant/tenant.alpha,URI:spiffe://agi/capability/message.invoke,URI:spiffe://agi/capability/memory.read" > "$tmp_dir/client.ext"
openssl ca -batch -config "$tmp_dir/ca.cnf" -extensions client_cert \
    -in "$tmp_dir/client.csr" -out "$tmp_dir/client.crt" -days 2
cat "$tmp_dir/client.crt" "$tmp_dir/ca.crt" > "$tmp_dir/client-chain.pem"

# Issue a separate, otherwise valid PQ identity and revoke it in the CA
# database. The resulting CRL must contain its serial and be enforced by the
# live QUIC server during client-certificate verification.
openssl genpkey -algorithm ML-DSA-65 -out "$tmp_dir/revoked-client.key"
openssl req -new -key "$tmp_dir/revoked-client.key" \
    -out "$tmp_dir/revoked-client.csr" -subj "/CN=agi-revoked-client"
openssl ca -batch -config "$tmp_dir/ca.cnf" -extensions revoked_client_cert \
    -in "$tmp_dir/revoked-client.csr" -out "$tmp_dir/revoked-client.crt" -days 2
cat "$tmp_dir/revoked-client.crt" "$tmp_dir/ca.crt" \
    > "$tmp_dir/revoked-client-chain.pem"
openssl ca -batch -config "$tmp_dir/ca.cnf" \
    -revoke "$tmp_dir/revoked-client.crt"
openssl ca -gencrl -batch -config "$tmp_dir/ca.cnf" -out "$tmp_dir/ca.crl"
revoked_serial="$(openssl x509 -in "$tmp_dir/revoked-client.crt" -noout -serial | cut -d= -f2)"
openssl crl -in "$tmp_dir/ca.crl" -noout -text | grep -Fq "$revoked_serial"

# An idle listener must return within its configured accept deadline.
"$binary" accept-timeout "$port" "$tmp_dir/server-chain.pem" \
    "$tmp_dir/server.key" "$tmp_dir/ca.crt" "$tmp_dir/ca.crl"

# A valid QUIC Initial followed by silence must not hold the listener
# or reserve an authenticated connection beyond the handshake deadline.
"$binary" stalled-server "$port" "$tmp_dir/server-chain.pem" \
    "$tmp_dir/server.key" "$tmp_dir/ca.crt" "$tmp_dir/ca.crl" \
    >"$tmp_dir/stalled-server.log" 2>&1 &
server_pid=$!
sleep 0.2
if ! timeout 10s "$binary" stalled-client "$port" "$tmp_dir/client-chain.pem" \
    "$tmp_dir/client.key" "$tmp_dir/ca.crt" "$tmp_dir/ca.crl"; then
    cat "$tmp_dir/stalled-server.log" >&2
    exit 1
fi
if ! wait "$server_pid"; then
    cat "$tmp_dir/stalled-server.log" >&2
    exit 1
fi
server_pid=
if ! grep -Fq "AGI QUIC server handshake/profile failed" "$tmp_dir/stalled-server.log"; then
    cat "$tmp_dir/stalled-server.log" >&2
    exit 1
fi

"$binary" server "$port" "$tmp_dir/server-chain.pem" \
    "$tmp_dir/server.key" "$tmp_dir/ca.crt" "$tmp_dir/ca.crl" >"$tmp_dir/server.log" 2>&1 &
server_pid=$!
sleep 1
if ! kill -0 "$server_pid" 2>/dev/null; then
    cat "$tmp_dir/server.log" >&2
    exit 1
fi
if ! timeout 30s "$binary" client "$port" "$tmp_dir/client-chain.pem" \
    "$tmp_dir/client.key" "$tmp_dir/ca.crt" "$tmp_dir/ca.crl"; then
    cat "$tmp_dir/server.log" >&2
    exit 1
fi
if ! wait "$server_pid"; then
    cat "$tmp_dir/server.log" >&2
    exit 1
fi
server_pid=

# A valid ML-DSA certificate whose serial is present in the CRL must not
# complete mutual authentication. The server's handshake result is decisive.
"$binary" revoked-server "$port" "$tmp_dir/server-chain.pem" \
    "$tmp_dir/server.key" "$tmp_dir/ca.crt" "$tmp_dir/ca.crl" >"$tmp_dir/revoked-server.log" 2>&1 &
server_pid=$!
sleep 1
if ! kill -0 "$server_pid" 2>/dev/null; then
    cat "$tmp_dir/revoked-server.log" >&2
    exit 1
fi
if ! timeout 30s "$binary" revoked-client "$port" \
    "$tmp_dir/revoked-client-chain.pem" "$tmp_dir/revoked-client.key" \
    "$tmp_dir/ca.crt" "$tmp_dir/ca.crl"; then
    cat "$tmp_dir/revoked-server.log" >&2
    exit 1
fi
wait "$server_pid"
server_pid=

# A client restricted to classical X25519 must not negotiate with the
# production server's X25519MLKEM768-only policy.
"$binary" reject-server "$port" "$tmp_dir/server-chain.pem" \
    "$tmp_dir/server.key" "$tmp_dir/ca.crt" "$tmp_dir/ca.crl" >"$tmp_dir/reject-server.log" 2>&1 &
server_pid=$!
sleep 1
if ! kill -0 "$server_pid" 2>/dev/null; then
    cat "$tmp_dir/reject-server.log" >&2
    exit 1
fi
if ! timeout 30s "$binary" classical-client "$port" "$tmp_dir/client-chain.pem" \
    "$tmp_dir/client.key" "$tmp_dir/ca.crt" "$tmp_dir/ca.crl"; then
    cat "$tmp_dir/reject-server.log" >&2
    exit 1
fi
wait "$server_pid"
server_pid=
# Keep hybrid X25519MLKEM768 key establishment but offer an RSA client
# identity. The strict server must reject classical client authentication.
openssl genpkey -algorithm RSA -pkeyopt rsa_keygen_bits:2048 \
    -out "$tmp_dir/classical-client.key"
openssl req -new -key "$tmp_dir/classical-client.key" \
    -out "$tmp_dir/classical-client.csr" -subj "/CN=agi-classical-client"
printf '%s\n' \
    "basicConstraints=critical,CA:FALSE" \
    "keyUsage=critical,digitalSignature" > "$tmp_dir/classical-client.ext"
openssl x509 -req -in "$tmp_dir/classical-client.csr" -CA "$tmp_dir/ca.crt" \
    -CAkey "$tmp_dir/ca.key" -CAcreateserial \
    -out "$tmp_dir/classical-client.crt" -days 2 \
    -extfile "$tmp_dir/classical-client.ext"
cat "$tmp_dir/classical-client.crt" "$tmp_dir/ca.crt" \
    > "$tmp_dir/classical-client-chain.pem"
"$identity_test" "$tmp_dir/client.crt" "$tmp_dir/server.crt" "$tmp_dir/classical-client.crt"

"$binary" reject-server "$port" "$tmp_dir/server-chain.pem" \
    "$tmp_dir/server.key" "$tmp_dir/ca.crt" "$tmp_dir/ca.crl" >"$tmp_dir/reject-signature-server.log" 2>&1 &
server_pid=$!
sleep 1
if ! kill -0 "$server_pid" 2>/dev/null; then
    cat "$tmp_dir/reject-signature-server.log" >&2
    exit 1
fi
if ! timeout 30s "$binary" classical-signature-client "$port" \
    "$tmp_dir/classical-client-chain.pem" "$tmp_dir/classical-client.key" \
    "$tmp_dir/ca.crt" "$tmp_dir/ca.crl"; then
    cat "$tmp_dir/reject-signature-server.log" >&2
    exit 1
fi
wait "$server_pid"
server_pid=
printf '%s\n' "test_pqc_quic_transport: PQ exchange, stalled-handshake deadline, revoked-leaf rejection, and classical downgrade rejection OK"
