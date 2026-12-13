# RAITH NULL reference computer

Run `sh scripts/test_null.sh`. Exact 26 PocketOS-Contracts at 063d75f,
native ATUM loader at 235cc76. ATUM owns Bootloader; RAITH composes the
remaining 25 interfaces. No RASTA, KEHMRA or PocketOS dependency.

Display and Touch reuse the existing RAITH classes. Timer is manually
advanced; Memory tracks explicit logical reservations, not host malloc.
System records reset/shutdown requests. Filesystem is bounded RAM with
implicit directories. Clock starts at the Unix epoch. Network accepts
only RAITH-NULL; Socket is a bounded in-memory echo fixture on port 7;
HTTP returns registered responses with simulated latency. Peripheral
states are injectable. No real network, DNS, TLS, physical IO or TX.

Smoke tests exercise the contract methods and selected failures.
Not exhaustive qualification. Host reset lifecycle, persistent application
filesystem, full networking and long-run resource stress remain open.
