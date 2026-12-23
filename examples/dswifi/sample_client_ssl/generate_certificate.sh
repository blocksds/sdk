#!/bin/bash
# SPDX-License-Identifier: CC0-1.0
#
# SPDX-FileContributor: Antonio Niño Díaz, 2026

echo "Network configuration of this computer:"
echo "********************************"
ip a
echo "********************************"

echo "Please, type the hostname or IP of the computer that will run the server:"
read SERVER_HOSTNAME

echo "Generating certificate for: [$SERVER_HOSTNAME]"

sed "s/__SERVER_HOSTNAME__/$SERVER_HOSTNAME/g" openssl.conf.template > openssl.conf

# Generate private key
openssl genrsa -out certs/root_key.pem 4096

# Generate certificate request
openssl req -new -subj '/CN=localhost' -config ./openssl.conf \
    -key certs/root_key.pem -out certs/root_csr.pem

# Generate certificate (valid for a year)
openssl x509 -req -days 365 -extensions v3_req -extfile openssl.conf \
    -in certs/root_csr.pem -signkey certs/root_key.pem -out certs/root_cert.pem

cp certs/root_key.pem key.pem
cp certs/root_cert.pem nitrofs/cert.pem
cp certs/root_cert.pem cert.pem
