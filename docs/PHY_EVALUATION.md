# PHY evaluation — AGI hardware backbone

The hardware-fabric decision is now a capability-driven architecture rather than a single hardware adapter list. UCIe, CXL, PCIe, and Ethernet are complementary backbone standards; platform providers advertise actual capabilities and the AGI core remains independent of CPU architecture and vendor.

The provider registry supports version/capability requirements, priority selection, and explicit legacy/software fallback. The current production message path remains the existing in-process bus/port implementation. No physical UCIe, CXL, PCIe, or Ethernet backend is implemented or claimed.

Legacy systems remain usable through older supported PCIe/Ethernet generations, explicit host-memory copies instead of coherent memory, existing local queues, and CPU execution when accelerators are absent. A fallback must never violate a caller's required semantics (for example, non-coherent memory cannot satisfy a coherent-memory requirement).

See [HARDWARE_FABRIC.md](HARDWARE_FABRIC.md) for the canonical architecture, provider contract, compatibility table, and staged hardware roadmap.
