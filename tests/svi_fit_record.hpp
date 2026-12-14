// The record of the library's own fit of the generated market: what the fit
// returns there at the default settings, which `golden/svi_fit_touchstone.json`
// holds as one build wrote it, and to which every build and the WebAssembly
// module are held. `golden/SVI-SCHEMA.md` says what the record is worth.

#pragma once

#include <nlohmann/json.hpp>

namespace touchstone::testing {

/// The record, as this build makes it: the market fitted at each expiry, and
/// the joined surface read between expiries. The test executable writes it
/// when it is asked to, and in no ordinary run.
[[nodiscard]] nlohmann::ordered_json fit_record();

}  // namespace touchstone::testing
