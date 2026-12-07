IPTERM - password-authenticated TCP controller/receiver

Build (Linux/macOS):
  cc -std=c11 -O2 -Wall -Wextra -Wpedantic controller.c common.c -o controller
  cc -std=c11 -O2 -Wall -Wextra -Wpedantic receiver.c common.c -o receiver

Build (Windows with MinGW):
  gcc -std=c11 -O2 -Wall -Wextra controller.c common.c -lws2_32 -o controller.exe
  gcc -std=c11 -O2 -Wall -Wextra receiver.c common.c -lws2_32 -o receiver.exe

Start receiver:
  ./receiver -p 'your-long-random-password' [port]

Connect controller:
  ./controller -p 'your-long-random-password' <receiver-ip> [port]
  ./controller -p 'your-long-random-password' -c "hostname" <receiver-ip> [port]

Authentication behavior:
- Both programs require a non-empty -p password.
- The controller sends the password during the HELLO handshake.
- The receiver compares it before entering the request-processing loop.
- Missing/wrong passwords are rejected and the connection is closed before a
  command can execute.

Security notes:
- This protocol is not encrypted. A network observer may capture the password
  and commands. Use only on a trusted network or add TLS (for example, through
  a properly configured TLS library or a VPN) before production deployment.
- Command-line arguments can be visible to other local users/process inspection.
  Use a dedicated account and restrict host access; a password prompt or secret
  file with strict permissions is preferable for deployments where this matters.
- Remote command execution is powerful. Restrict network access with a firewall
  and implement a strict command allowlist before exposing the receiver.
