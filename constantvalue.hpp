#ifndef CONSTANT_VALUE_HPP
#define CONSTANT_VALUE_HPP

#include<iostream>

namespace constantvalue {

    namespace physical {
        inline constexpr double SpeedOfLight = 299792458.0;
        inline constexpr double Pi = 3.1415926535897932;
    }

    namespace wgs84 {
        inline constexpr double AxisWgs84 = 6378137.0;
        inline constexpr double EccentricitySquared = 0.0066943800229;
    }
}

#endif
