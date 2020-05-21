#include "mixer.h"

namespace Mixer {

void mixer_deleter::operator()(struct mixer *m) const { mixer_close(m); }



}  // namespace Mixer
