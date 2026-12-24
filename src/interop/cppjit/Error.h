// Configures CppInterOp/Result.h for cppjit's own errors, as
// CppInterOp/Error.h does for CppInterOp's: its C names start with cppjit_
// and its C++ templates are in the namespace cppjit_result. Include this
// header, never Result.h. The guard symbol, cppjit_abi_breaking_checks_on or
// _off, is defined by the one source of libcppjit that includes it after
// #define CPPJIT_DEFINE_ABI_BREAKING_CHECKS.

#ifndef CPPJIT_ERROR_H
#define CPPJIT_ERROR_H

#include "cppjit/Config.h" // CPPJIT_ENABLE_ABI_BREAKING_CHECKS

#ifdef RESULT_H_DEFINE_CHECKS_SYMBOL
#error "define CPPJIT_DEFINE_ABI_BREAKING_CHECKS instead"
#endif
#ifdef CPPJIT_DEFINE_ABI_BREAKING_CHECKS
#define RESULT_H_DEFINE_CHECKS_SYMBOL
#endif
#define RESULT_H_ENABLE_CHECKS CPPJIT_ENABLE_ABI_BREAKING_CHECKS
#define RESULT_H_PREFIX cppjit
#define RESULT_H_NAMESPACE cppjit_result
#include "CppInterOp/Result.h"

#include <cstdint>
#include <string>

namespace cppjit {

/// A name that does not stand for what was asked for. A normal answer.
enum class LookupError : uint8_t {
  NotALiteral = 1, ///< not true, false or nullptr
};
inline std::string describe(LookupError /*E*/) { return "not a literal value"; }

struct Errors {
  using Kinds = cppjit_result::Kinds<LookupError>;
};
using Error = cppjit_result::Error<Errors>;
using Reason = cppjit_result::Reason<Errors>;
template <typename T, typename E = Reason>
using Result = cppjit_result::Result<T, E>;

} // namespace cppjit

#endif // CPPJIT_ERROR_H
