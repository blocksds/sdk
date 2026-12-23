#!/bin/bash
# SPDX-License-Identifier: CC0-1.0
#
# SPDX-FileContributor: Antonio Niño Díaz, 2026

echo "Network configuration of this computer:"
echo "********************************"
ip a
echo "********************************"

echo "Please, type the hostname or IP of the computer that will run the server:"
read SERVER_IP

echo "Generating certificate for: [$SERVER_IP]"

# Command obtained from: https://letsencrypt.org/docs/certificates-for-localhost

openssl req -x509 -out cert.pem -keyout key.pem \
   -newkey rsa:4096 -nodes -sha256 \
   -subj '/CN=localhost' -extensions EXT -config <( \
   printf "[dn]\nCN=$SERVER_IP\n[req]\ndistinguished_name = dn\n[EXT]\nsubjectAltName=DNS:$SERVER_IP\nkeyUsage=digitalSignature\nextendedKeyUsage=serverAuth")

cp cert.pem nitrofs/cert.pem
