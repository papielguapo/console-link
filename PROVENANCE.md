# Source and dependencies

- CONSOLE LINK is developed for papielguapo using C++17 and JUCE 8.
- JUCE is fetched separately at the revision pinned in `CMakeLists.txt`; its own licensing applies. See https://juce.com/legal/juce-8-licence/.
- The native HEAT coefficient engine and lookup data were adapted from the owner's supplied FL HEAT project. Comparisons in this repository concern that supplied implementation, not independently measured commercial Pro Tools HEAT hardware/software.
- The resampling engine was adapted from the owner's supplied FL Resampling Quality project.
- The metal artwork and handwritten signature were supplied by the owner's existing plugin projects.
- SSL, Avid, Pro Tools and HEAT are names of their respective owners. This project is not an endorsed SSL or Avid product.
- Tolerance is a bounded, minimum-phase design inspired by small RC circuit variations. It is not a measured SSL 4000 model, and its percentage is not a physical component-tolerance percentage.

No assertion of third-party endorsement or exact proprietary metering calibration is made.
