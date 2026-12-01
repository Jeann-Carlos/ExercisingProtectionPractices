# Exercising Protection Practices

[![CI](https://github.com/Jeann-Carlos/ExercisingProtectionPractices/actions/workflows/ci.yml/badge.svg)](https://github.com/Jeann-Carlos/ExercisingProtectionPractices/actions/workflows/ci.yml)

My work on labs 1 and 2 of MIT 6.858, Computer Systems Security (spring 2020 edition). The labs use zookws, a small web server written in C, and zoobar, a Python web application on top of it where users trade credits called zoobars. Lab 1 is about finding buffer overflows in the web server, exploiting them to run code on the server, and then fixing them. Lab 2 is about privilege separation: splitting the server and the application into parts that run as different users in a chroot jail, so that one flaw cannot compromise everything.

To confirm several of the vulnerabilities I had to learn C, x86-64 assembly and gdb along the way.

## Features

- **Exploits** (`exploit-2.py`, `exploit-3.py`, `exploit-4.py`): requests that overflow the request-path buffer in `zookd`. They inject shellcode on an executable stack and, with a non-executable stack, return into existing code to delete a protected file. They were written against the original, unpatched server.
- **Buffer overflow fixes** in `http.c` and `zookd.c`: request lines and headers that are too long are now refused instead of being copied into fixed-size stack buffers, and the CGI header and directory-index code check their lengths.
- **Privilege separation** in `zook.conf`: the dispatcher, the static file server and the dynamic (CGI) server each run as their own user and group in the `/jail` chroot, and each file server only runs CGI programs owned by an allowed user.
- **Authentication service** (`zoobar/auth-server.py`, `zoobar/auth_client.py`): login, registration and token checks moved out of the web application into an RPC service with its own user and its own credentials database, which the web application cannot read.
- **Parser tests** (`tests/http_test.c`) built with AddressSanitizer, so a reintroduced overflow fails the build in CI.

## Tech stack

- C99 (zookws web server) with OpenSSL
- Python 2.7 (zoobar application, exploits and the course check scripts)
- x86-64 assembly (`shellcode.S`), gdb
- Linux chroot jails, users, groups and file permissions
- GitHub Actions CI: build with `-Wall -Werror` and run the parser tests

## Getting started

The web server builds and its tests run on any recent Linux:

```sh
git clone https://github.com/Jeann-Carlos/ExercisingProtectionPractices.git
cd ExercisingProtectionPractices
sudo apt-get install build-essential libssl-dev   # Debian or Ubuntu
make        # builds zookld, zookd and zookfs
make test   # runs the parser tests
```

Running the full zoobar site needs the course virtual machine, because the application is Python 2 code and the setup script copies Python 2.7 and system libraries into the jail:

```sh
sudo make setup             # builds /jail and initializes the databases
sudo ./zookld zook.conf     # starts the server on port 8080
make check                  # the course's lab 2 checks
```

`clean-env.sh` runs a server binary with an empty environment and address space randomization turned off, so stack addresses are the same between runs. The exploits rely on this.

## Configuration

`zook.conf` defines the services that `zookld` starts. Each service has its own user ID, and `/jail` as its root directory.

| Service | Program | User | Role |
| --- | --- | --- | --- |
| `zookd` | `zookd` | 61011 | Accepts connections on port 8080 and passes each one to a service by URL. |
| `static_svc` | `zookfs` | 61013 | Serves HTML, images, CSS and the icon. |
| `dynamic_svc` | `zookfs` | 61012 | Runs the zoobar application (`zoobar/index.cgi`). |
| `auth_svc` | `zoobar/auth-server.py` | 61017 | Checks passwords and issues login tokens. |
| `echo_svc` | `zoobar/echo-server.py` | 61010 | Sample RPC service from the course. |

`chroot-setup.sh` sets the owners and permissions of the databases to match: only the authentication service can read the credentials database.

## How it works

1. `zookld` reads `zook.conf`, starts each service under its user ID in the jail, and gives `zookd` a socket to each HTTP service.
2. `zookd` reads the request line, matches the path against each service's `url` pattern, and sends the connection to that service.
3. `zookfs` reads the headers, then serves a file or runs a CGI program.
4. The zoobar application calls the authentication service over a Unix socket through `rpclib`, instead of reading the credentials itself.

| File | Role |
| --- | --- |
| `zookld.c`, `zookd.c`, `zookfs.c` | Launcher, dispatcher and file server. |
| `http.c` | Request parsing and file, directory and CGI serving shared by the servers. |
| `zoobar/` | The zoobar Flask application, its databases and its RPC services. |
| `profiles/` | Sample user profiles from the course. |
| `shellcode.S`, `run-shellcode.c` | Shellcode used by the exploits, and a program to test it. |

## Tests

```sh
make test
```

The tests feed requests to the parser in `http.c` through a socket pair. They check URL decoding, request-line and header parsing, and that request lines and headers longer than their buffers are refused. The test binary is built with AddressSanitizer and UndefinedBehaviorSanitizer, so any out-of-bounds write fails it; the original header code fails this test.

`make check` runs the course's lab 2 checks, which need root and the course virtual machine.

## Project structure

```
zookld.c zookd.c zookfs.c http.c http.h   web server
zook.conf                                 services, users and URL routing
chroot-setup.sh chroot-copy.sh            builds the /jail chroot
exploit-*.py shellcode.S run-shellcode.c  lab 1 exploits
zoobar/                                   zoobar application and RPC services
profiles/                                 sample zoobar profiles
env/                                      passwd, group and shadow files used by the course checks
tests/http_test.c                         parser tests
.github/workflows/ci.yml                  CI
```

## License and credits

- The lab code and the zoobar application were written by the MIT 6.858 course staff and are released under the MIT license. See [`LICENSE`](LICENSE).
- The exploits, the overflow fixes, the service configuration and the authentication service are my work on the labs.
