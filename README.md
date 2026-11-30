# ExercisingProtectionPractices

Labs 1 and 2 of MIT 6.858 (Computer Systems Security, spring 2020). The labs use "zoobar", a small Python web application where users trade credits called zoobars, to practice server-side sandboxing and privilege separation. Using the provided code, we built a privilege-separated web server, looked for security holes, and split the application into lower-privileged parts to limit the damage of any single flaw. We also found buffer-overflow vulnerabilities and used them to run code on the server remotely and bypass non-executable stack protection.

The labs also meant learning new tools quickly: I had to learn C, x86 assembly, and gdb to confirm several of the vulnerabilities. Understanding real attacks and defenses takes broad knowledge of the infrastructure involved, because security weaknesses often show up in unexpected places.

## Lab 1

* Protect the tokens and passwords that users enter on the zoobar site.
* Configure the authentication service and what can run on the client.
* Handle authentication for new users.
* Fix the buffer overflows in the web server.
* Manage permissions and access to services.

## Lab 2

* Split zoobar into separate services (`zook.conf`), each running as its own user inside a chroot jail (`chroot-setup.sh`).
* Move authentication into a separate RPC service (`zoobar/auth-server.py`) with its own credentials database.
* Hash and salt stored passwords with PBKDF2 (`zoobar/pbkdf2.py`).
* Move zoobar transfers into an isolated bank service (`zoobar/bank-server.py`).
* Run user profile code in a sandbox (`zoobar/profile-server.py`, `zoobar/sandboxlib.py`).

## Tools

C, x86 assembly, Python, gdb, Linux chroot and user IDs.
