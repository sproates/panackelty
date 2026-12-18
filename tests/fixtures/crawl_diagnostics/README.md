# Catalogue diagnostic fixtures

Run through `sh tests/crawl_acceptance.sh`. The harness stages this project in its
temporary build directory and copies the actual catalogue `diagnostics.panack`
module beside the entry. Applications cannot be package dependencies, and this
keeps the tested formatter identical to the application without storing a second
copy. The relative crawl dependency has the same depth in both locations.

The four source/saved checks cover handler failures, traps, cancellation, stop
reasons, rejected/failed/unknown deliveries, scheduler admission/draining, and both
page and shared sink finalisation. Unknown external effects remain labelled unknown.
