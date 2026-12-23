# Sample SSL client example

This example shows how to run a TCP client on the DS that connects with SSL to a
server written in python.

## 1. Generate the public certificate and private key

Note: This isn't an ideal way to configure a certificate. Normally you would
create a certificate chain so that you can replace leaf certificates if they are
compromised (without affecting the root certificate). However, this is out of
scope for this example at the moment. It creates a single certificate, which is
good enough for this example.

Run:

```sh
generate_certificate.sh
```

It asks you about the IP/hostname of the machine that will run the server. Check
the output of `ip a` and use the IP of your home network. The script will copy
the public certificate to the `nitrofs` folder once it is generated so that the
DS application can use it.

The private key is only needed by the server (the Python script), and the public
certificate is needed by the server and the client.

## 2. Build the NDS ROM

You can build the release version of this example with:

```sh
make
```

or the debug version with debug logs from the ARM7 with:

```sh
make DEBUG=1
```

## 3. Run the demo

Start the server:

```sh
python3 ssl_server.py
```

Once the server is running, start the NDS application and type the IP/hostname
of your server.
