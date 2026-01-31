// Minimal ArxTypeTraits replacement for std::conditional
// This is a compatibility header for Bitfield.h

#ifndef ARXTYPETRAITS_H_
#define ARXTYPETRAITS_H_

#include <type_traits>

// std::conditional is part of C++11 standard library
// No additional wrapper needed, just include the standard header
namespace std {
    // std::conditional is already available in <type_traits>
    // This file exists for compatibility with Bitfield.h include
}

#endif // ARXTYPETRAITS_H_
