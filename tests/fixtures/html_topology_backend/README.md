# Topology storage benchmark controls

These modules are retained experimental controls for
`tests/html_topology_benchmark.sh`, not production parser implementations.

- `binary.panack`: rejected binary persistent slot tree.
- `wide.panack`: rejected 32-way tree with individual value leaves.
- `flat.panack`: matched flat Map API, including ID checks, work accounting and
  structured results. Run through the driver's `tree` mode when comparing APIs.

The selected candidate lives in `packages/html/src/topology_slots.panack`. See the
[measurement record](../../../docs/roadmap/records/html-topology-backend.md).
