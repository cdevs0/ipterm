### **IPTerm: My lightweight remote command runner in C11**

I wanted a simple way to execute commands on a remote machine without pulling in massive networking frameworks or external libraries, so I built IPTerm. It's a lightweight remote command execution tool written entirely in native C11 using raw TCP sockets and OS APIs.

The repo is split into three main files:

* `common.c` handles all the shared socket stuff and protocol framing.
* `controller.c` is the client you run locally to send commands.
* `receiver.c` runs on the target machine, listens for connections, and actually runs the stuff.

#### **How it works (Flow)**

```
Controller ──(TCP)──> Receiver ──> Auth ──> Check Allowlist ──> Run Process ──> Send Results Back

```

#### **Key Implementation Details**

* **Framing:** Since TCP is a byte stream, I couldn't just assume `recv` would grab a full message in one go. I implemented a custom framed message protocol with a header specifying the message type, request ID, and payload length so the receiver knows when it has a complete packet.
* **Auth:** It uses a basic password handshake (`MSG_HELLO` -> `MSG_HELLO_OK` or `MSG_ERROR`). I wrote a custom constant-time-ish comparison function to help mitigate early-exit timing leaks, though it's definitely not a substitute for proper TLS/crypto.
* **Allowlist:** To keep things somewhat secure, the receiver checks incoming commands against an allowlist (`command_allowed()`) before passing them to the OS.
* **Cross-Platform Execution:** This was the trickiest part. On Windows, `execute_windows()` sets up anonymous pipes with `CreatePipe()` and spawns the process using `CreateProcessA()` with redirected stdout/stderr. On POSIX, it falls back to a standard implementation. Both pack the exit status into the first 4 bytes of the response buffer followed by the command's output.

#### **Building it**

Pretty straightforward with GCC:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 common.c controller.c -o controller.exe -lws2_32
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 common.c receiver.c -o receiver.exe -lws2_32

```

#### **What's missing / TODOs**

It works for basic use cases, but it's far from production-ready. Right now it only supports a single shared password, traffic is totally unencrypted (no TLS), and the Windows pipe-reading loop can block or drop data if the output buffer fills up completely. Adding timeouts, proper TLS, and handling concurrent clients are next on the list if I keep working on it.

*Tags: `#c` `#systemsprogramming` `#networking` `#mlhacks*`