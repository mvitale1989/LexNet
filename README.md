# LexNet

Minimalist autonomic networking stack.

Note that this project is a work-in-progress, and may not be fully ready for production usage.


### Project Goals

What LexNet is: a radically simple, self-managing networking stack.
* **Hyperconvergent, autonomic sprawl network**: any device is a router. Connect any two LexNet machines with a cable, and you have an automatically configured network traffic path.
  * Add a second cable between the same hosts, and your aggregate bandwidth is doubled through plain ECMP. If you are using MPTCP, even your single-connection speed is doubled.
  * Keep adding cables to get more bandwidth and redundancy. No further configuration needed, only cable plugging.
  * No interfaces dedicated to the control plane: mDNS traffic, application traffic, and control plane traffic share all available bandwidth across all interfaces. Control plane traffic maintains absolute priority via Linux Traffic Control (`tc`).
  * Everything is a router, making multihoming trivial.
  * Worried about application servers holding your entire datacenter's routing table? On those hosts, run LexNet in "server mode" to avoid holding in memory more than what that host needs for itself
* **Radically L3**: no switches, no VLANs, no link aggregation, and no hidden legacy trickery. Just physical cables, IPv6, and ECMP (plus MPTCP for extra speed) for the data plane. VRFs, WireGuard, and BGP for the control plane.
  * *"If something's not there, don't pretend that it is"* — LexNet's stance on switches, VLANs, and stretching L2 domains beyond a single, physical wire.  
  * Need the traffic isolation? Complement LexNet with zero-trust configuration for your hosts: each machine is responsible for its own security.
  * Need legacy L2 trickery? Build it as an overlay on top of LexNet.
* **Simple mDNS-based discovery protocol for establishing control plane tunnels**.
  * Worried about multicast scalability? Don't be. We are in a pure L3 realm with no switches or VLANs. Multicast traffic with `ttl=1` lives and dies over a single cable. The only multicast traffic a host will ever see originates from its directly connected neighbors.
* **Identity is all you need**: algorithmically derive your host's loopback IPs (both control plane and data plane) directly from the host's identity X.509 certificate.
  * Corollary: **no DNS server needed**. An NSS module resolves any name in your Autonomic Domain locally without depending on an internal, centralized DNS architecture.
  * Corollary: **DHCP needed**. Each host self-assigns its loopback IPs. Say yes to fate sharing, say no to cascading failures caused by external stateful components.
  * You control certificate distribution: as long as you avoid giving hosts the same LexNet Identifier, you're free from IP collisions.
  * Certificate distribution is the only bootstrap step you need to manage.
* **Future plans**: CRL endpoints and native TPM support to protect the host identity private key.

What LexNet is not: a solution to every networking problem ever.
* Its primary goals are self-configuration and simplicity, while ideally remaining flexible and scalable. The author feels that many ([but not all](https://en.wikipedia.org/wiki/Law_of_conservation_of_complexity)) of the mainstream choices in networking design are not compatible with this project's primary goals, and needed some radical rethinking, like the removal of any L2 stretching beyond a physical wire, and moving some complexity like routing and traffic isolation to the hosts rather than keeping it in the network.
* [RFC8994 (ACP, an Autonomic Control Plane)](https://www.rfc-editor.org/rfc/rfc8994.html) is an autonomic networking standard that has been influential for this project, but it makes an effort to fit within the current enterprise networking practices, rather than approaching them from the ground up. For this reason, the resulting complexity of the standard goes beyond what this project envisions for network self-configuration
  * This project also attempts to minimize the amount of code to write and maintain. For instance, by choosing to introduce the GRASP protocol, ACP ties its usability to the existence of a new software application and library that must be built and maintained over time. The author believes that the choice of mDNS, a protocol that's not exclusive to autonomic networking, indirectly brings better chances of this project being supported over time due to wider developer interest (bug fixes to an mDNS library would come for reasons unrelated to LexNet) and lower maintainer load.
