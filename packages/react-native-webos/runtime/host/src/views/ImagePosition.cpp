#include "ImagePosition.h"

namespace rnwebos {

double EdgeDistance::offset(double room, double pointScale) const {
  const auto distance = room * share + points * pointScale;
  return fromEnd ? room - distance : distance;
}

} // namespace rnwebos
