//===--- Py.h - Where cppjit raises CppInterOp's errors ---------*- C++ -*-===//
//
// Part of cppjit, under the Apache License v2.0 with LLVM Exceptions.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// The boundary between cppjit and Python: its entry points, which raise an
// error of CppInterOp as the Python exception of its kind (Py.cxx), and the
// Python classes of those exceptions, kept in the state of cppjit's module.
// Put here: a new entry point or class.
//
//===----------------------------------------------------------------------===//

#ifndef CPYRT_PY_H
#define CPYRT_PY_H

#include "cpyrt.h" // Python.h, with PY_SSIZE_T_CLEAN

#include <initializer_list>
#include <string_view>

namespace py {

/// The Python classes of the boundary, one strong reference to each in the
/// state of cppjit's module: the exceptions of CppInterOp's errors, all
/// TypeErrors, and the struct sequences of the records in their attributes.
struct BoundaryTypes {
  PyObject* OverloadError;
  PyObject* AmbiguityError; ///< an OverloadError
  PyObject* DeductionError; ///< an OverloadError
  PyObject* InstantiationError;
  PyTypeObject* Candidate;  ///< in OverloadError.candidates
  PyTypeObject* Diagnostic; ///< in InstantiationError.diagnostics
};

/// The classes in the state of cppjit's module (cpyrtModule.cxx).
const BoundaryTypes& boundaryTypes();

/// Makes the classes into \p Types and adds the exceptions to \p Module, as
/// the module is made. False, with an exception pending, if that fails.
bool addBoundaryTypes(PyObject* Module, BoundaryTypes& Types);

/// Raises \p Inner, an error of CppInterOp, as the Python exception of its
/// kind, with what cppjit was doing, the concatenation of \p Context, in
/// front of its message. It replaces an exception that is still pending. Out
/// of line, text included, so that a caller keeps only the call on its error
/// path.
void raiseInteropError(std::initializer_list<std::string_view> Context,
                       Cpp::Error Inner);

/// Raises \p Msg as \p Type; one of the classes above also keeps the
/// attributes of \p First.
void raiseCollected(PyObject* Type, PyObject* Msg, PyObject* First);

} // namespace py

#endif // CPYRT_PY_H
