//===--- Py.cxx - Raising CppInterOp's errors in Python ------------------===//
//
// Part of cppjit, under the Apache License v2.0 with LLVM Exceptions.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Builds the Python exception of an error of CppInterOp, with what CppInterOp
// knows about it as attributes, and raises it: the one place where cppjit
// turns such an error into Python's. It calls CPython as C code does: a call
// that fails returns NULL or -1 and leaves its exception pending; the code
// stops, drops what it holds, and Python raises that exception instead. Put
// here: how an error looks in Python.
//
//===----------------------------------------------------------------------===//

#include "Py.h"
#include "PyStrings.h"

#include <string>
#include <string_view>

using namespace cppjit;
namespace PyStrings = cpyrt::PyStrings;

namespace {

const char* text(Cpp::DeductionError::Reason R) {
  switch (R) {
  case Cpp::DeductionError::Incomplete:
    return "incomplete";
  case Cpp::DeductionError::Conflicting:
    return "conflicting";
  case Cpp::DeductionError::Mismatch:
    return "mismatch";
  case Cpp::DeductionError::InvalidExplicitArg:
    return "invalid_explicit_argument";
  case Cpp::DeductionError::Substitution:
    return "substitution";
  case Cpp::DeductionError::Constraint:
    return "constraint";
  default: // Other, and what a newer CppInterOp adds
    return "other";
  }
}

const char* text(Cpp::OverloadError::Candidate::Reason R) {
  switch (R) {
  case Cpp::OverloadError::Candidate::Viable:
    return "viable";
  case Cpp::OverloadError::Candidate::TooFewArgs:
    return "too_few_arguments";
  case Cpp::OverloadError::Candidate::TooManyArgs:
    return "too_many_arguments";
  case Cpp::OverloadError::Candidate::NoConversion:
    return "no_conversion";
  case Cpp::OverloadError::Candidate::Deduction:
    return "deduction";
  case Cpp::OverloadError::Candidate::Constraint:
    return "constraint";
  default: // Other, and what a newer CppInterOp adds
    return "other";
  }
}

/// A str of \p S, UTF-8. What does not decode is replaced: the texts of
/// Clang and of the system need not be UTF-8.
PyObject* str(std::string_view S) {
  return PyUnicode_DecodeUTF8(S.data(), static_cast<Py_ssize_t>(S.size()),
                              "replace");
}
/// A str of \p S, or None if it is empty: for what may be absent.
PyObject* strOrNone(const char* S) { return *S ? str(S) : Py_NewRef(Py_None); }

/// Sets the attribute \p Name, one of PyStrings, of \p Obj to \p Value,
/// a new reference, or null if making it failed.
bool setAttr(PyObject* Obj, PyObject* Name, PyObject* Value) {
  if (!Value)
    return false;
  const int R = PyObject_SetAttr(Obj, Name, Value);
  Py_DECREF(Value);
  return R == 0;
}

/// Sets the field \p I of \p Record, a new struct sequence, to \p Value, a new
/// reference, or null if making it failed.
bool setField(PyObject* Record, Py_ssize_t I, PyObject* Value) {
  if (!Value)
    return false;
  PyStructSequence_SetItem(Record, I, Value); // steals; cannot fail
  return true;
}

/// The number of elements that iterating \p L gives: none if the library's
/// are smaller than this cppjit knows (an older CppInterOp), whatever size().
template <typename T> Py_ssize_t count(const Cpp::ListView<T>& L) {
  return L.at(0) ? static_cast<Py_ssize_t>(L.size()) : 0;
}

/// An exception of \p Type with the text \p Msg.
PyObject* newException(PyObject* Type, const std::string& Msg) {
  PyObject* Text = str(Msg);
  PyObject* Exc = Text ? PyObject_CallOneArg(Type, Text) : nullptr;
  Py_XDECREF(Text);
  return Exc;
}

/// What Clang reported, as a tuple of cppjit.Diagnostic records.
PyObject* diagnosticsOf(const Cpp::ListView<Cpp::Diagnostic>& Diags) {
  static const char* const Severities[] = {"note", "warning", "error", "fatal"};
  PyTypeObject* Type = py::boundaryTypes().Diagnostic;
  PyObject* Tuple = PyTuple_New(count(Diags));
  Py_ssize_t I = 0;
  for (const Cpp::Diagnostic* D : Diags) {
    if (!Tuple)
      break;
    // In the order of the fields of Diagnostic; file, line and column are
    // None for a diagnostic without a location.
    const auto S = static_cast<unsigned>(D->Severity);
    const bool At = *D->File;
    PyObject* Rec = PyStructSequence_New(Type);
    if (Rec && !(setField(Rec, 0, str(S < 4 ? Severities[S] : "unknown")) &&
                 setField(Rec, 1, str(D->Message)) &&
                 setField(Rec, 2, strOrNone(D->File)) &&
                 setField(Rec, 3,
                          At ? PyLong_FromUnsignedLong(D->Line)
                             : Py_NewRef(Py_None)) &&
                 setField(Rec, 4,
                          At ? PyLong_FromUnsignedLong(D->Column)
                             : Py_NewRef(Py_None)) &&
                 setField(Rec, 5, str(D->Rendered))))
      Py_CLEAR(Rec);
    if (Rec)
      PyTuple_SET_ITEM(Tuple, I++, Rec); // steals; cannot fail
    else
      Py_CLEAR(Tuple);
  }
  return Tuple;
}

/// Each candidate of \p O: its signature, why it does not fit, and what
/// Clang says about that (None if nothing), as a tuple of cppjit.Candidate
/// records.
PyObject* candidatesOf(const Cpp::OverloadError& O) {
  PyTypeObject* Type = py::boundaryTypes().Candidate;
  PyObject* Tuple = PyTuple_New(count(O.Candidates));
  Py_ssize_t I = 0;
  for (const Cpp::OverloadError::Candidate* C : O.Candidates) {
    if (!Tuple)
      break;
    const Cpp::DeductionError* D = C->Deduced.at(0);
    const char* Why = O.Why == Cpp::OverloadError::Deleted ? "deleted"
                      : D                                  ? text(D->Why)
                                                           : text(C->Why);
    // In the order of the fields of Candidate.
    PyObject* Rec = PyStructSequence_New(Type);
    if (Rec && !(setField(Rec, 0,
                          str(interop::GetCandidateSignature(
                              interop::TCppMethod_t(C->Func.data)))) &&
                 setField(Rec, 1, str(Why)) &&
                 setField(Rec, 2, strOrNone(D ? D->Detail : ""))))
      Py_CLEAR(Rec);
    if (Rec)
      PyTuple_SET_ITEM(Tuple, I++, Rec); // steals; cannot fail
    else
      Py_CLEAR(Tuple);
  }
  return Tuple;
}

/// The exception for an OverloadError \p O: a DeductionError if the one
/// template that was tried cannot take the arguments, an AmbiguityError if
/// several candidates fit equally well, else an OverloadError. Each has
/// reason and candidates, the signature of each candidate and why it does
/// not fit; a DeductionError also has the template parameter at fault.
PyObject* overloadException(const Cpp::OverloadError& O,
                            const std::string& Msg) {
  const py::BoundaryTypes& Types = py::boundaryTypes();
  const Cpp::OverloadError::Candidate* Single =
      O.Why == Cpp::OverloadError::NoViable && O.Candidates.size() == 1
          ? O.Candidates.at(0)
          : nullptr;
  const Cpp::DeductionError* Deduction =
      Single ? Single->Deduced.at(0) : nullptr;
  PyObject* Type = Types.OverloadError;
  const char* Reason = "no_match";
  if (Deduction) {
    Type = Types.DeductionError;
    Reason = text(Deduction->Why);
  } else if (O.Why == Cpp::OverloadError::Ambiguous) {
    Type = Types.AmbiguityError;
    Reason = "ambiguous";
  } else if (O.Why == Cpp::OverloadError::Deleted) {
    Reason = "deleted";
  }
  PyObject* Exc = newException(Type, Msg);
  // parameter: None if Clang names none.
  if (Exc && !(setAttr(Exc, PyStrings::gReason, str(Reason)) &&
               setAttr(Exc, PyStrings::gCandidates, candidatesOf(O)) &&
               (!Deduction || setAttr(Exc, PyStrings::gParameter,
                                      strOrNone(Deduction->ParamName)))))
    Py_CLEAR(Exc);
  return Exc;
}

/// The exception for \p E, with the text \p Msg: of the class of its kind.
PyObject* cppException(const Cpp::Error& E, const std::string& Msg) {
  if (const auto* O = E.getAs<Cpp::OverloadError>())
    return overloadException(*O, Msg);
  if (const auto* I = E.getAs<Cpp::InstantiationError>()) {
    PyObject* Exc = newException(py::boundaryTypes().InstantiationError, Msg);
    if (Exc &&
        !(setAttr(Exc, PyStrings::gSpecialization,
                  I->Specialization
                      ? str(interop::GetScopedFinalName(
                            interop::TCppScope_t(I->Specialization.data)))
                      : Py_NewRef(Py_None)) &&
          setAttr(Exc, PyStrings::gDiagnostics, diagnosticsOf(I->Diagnostics))))
      Py_CLEAR(Exc);
    return Exc;
  }
  // A kind without a class of its own: a TypeError, as before.
  return newException(PyExc_TypeError, Msg);
}

/// Whether \p Type is one of the exception classes of BoundaryTypes.
bool isErrorClass(PyObject* Type) {
  const py::BoundaryTypes& T = py::boundaryTypes();
  return Type == T.OverloadError || Type == T.AmbiguityError ||
         Type == T.DeductionError || Type == T.InstantiationError;
}

} // namespace

void py::raiseInteropError(std::initializer_list<std::string_view> Context,
                           Cpp::Error Inner) {
  std::string Msg;
  for (std::string_view Part : Context)
    Msg += Part;
  Msg += ": ";
  Msg += interop::GetErrorMessage(Inner);
  // It replaces an exception that a caller left pending, such as the one of
  // a PyArg_ParseTuple that did not match before one that did, as
  // PyErr_SetObject does in C; the calls that make the new exception run
  // without it. If making it fails, the failure is pending instead.
  PyErr_Clear();
  if (PyObject* New = cppException(Inner, Msg)) {
    // A new exception gets the exception that Python handles as its
    // context, as one that Python code raises there would.
    PyErr_SetObject(reinterpret_cast<PyObject*>(Py_TYPE(New)), New);
    Py_DECREF(New);
  }
}

void py::raiseCollected(PyObject* Type, PyObject* Msg, PyObject* First) {
  PyErr_Clear(); // as in raiseInteropError
  if (!isErrorClass(Type)) {
    PyErr_SetObject(Type, Msg);
    return;
  }
  // If keeping the attributes fails, the failure is raised instead.
  PyObject* Exc = PyObject_CallOneArg(Type, Msg);
  PyObject* From = Exc ? PyObject_GetAttr(First, PyStrings::gDict) : nullptr;
  PyObject* To = From ? PyObject_GetAttr(Exc, PyStrings::gDict) : nullptr;
  if (To && PyDict_Update(To, From) == 0)
    PyErr_SetObject(Type, Exc);
  Py_XDECREF(To);
  Py_XDECREF(From);
  Py_XDECREF(Exc);
}

bool py::addBoundaryTypes(PyObject* Module, BoundaryTypes& Types) {
  // Made here, as the module is made, and not at the first error, which
  // threads of a free-threaded build may raise at once. The records are
  // struct sequences: their fields by name and by index.
  static PyStructSequence_Field CandidateFields[] = {
      {"signature", "the C++ signature of the function"},
      {"reason", "why it does not fit the arguments"},
      {"detail", "what Clang says about that, or None"},
      {nullptr, nullptr}};
  static PyStructSequence_Desc Candidate = {"cppjit.Candidate",
                                            "A C++ function that a call tried.",
                                            CandidateFields, 3};
  static PyStructSequence_Field DiagnosticFields[] = {
      {"severity", "note, warning, error or fatal"},
      {"message", "the text of the diagnostic"},
      {"file", "the file, or None"},
      {"line", "the line, or None"},
      {"column", "the column, or None"},
      {"rendered", "the diagnostic as Clang prints it"},
      {nullptr, nullptr}};
  static PyStructSequence_Desc Diagnostic = {
      "cppjit.Diagnostic", "What Clang reported.", DiagnosticFields, 6};
  // The module's attributes are what _load_backend reads, and so pickle
  // through the cppjit package; the state also owns a reference.
  auto AddRecord = [Module](PyTypeObject*& Slot, PyStructSequence_Desc* Desc,
                            const char* Name) {
    Slot = PyStructSequence_NewType(Desc);
    return Slot && PyModule_AddObjectRef(
                       Module, Name, reinterpret_cast<PyObject*>(Slot)) == 0;
  };
  if (!AddRecord(Types.Candidate, &Candidate, "Candidate") ||
      !AddRecord(Types.Diagnostic, &Diagnostic, "Diagnostic"))
    return false;
  auto Add = [Module](PyObject*& Slot, const char* Name, const char* Doc,
                      PyObject* Base) {
    const std::string Qualified = std::string("cppjit.") + Name;
    Slot = PyErr_NewExceptionWithDoc(Qualified.c_str(), Doc, Base, nullptr);
    return Slot && PyModule_AddObjectRef(Module, Name, Slot) == 0;
  };
  return Add(Types.OverloadError, "OverloadError",
             "No C++ function fits the arguments. `reason` says why, and "
             "`candidates` has the signature of each function that was tried "
             "and why it does not fit.",
             PyExc_TypeError) &&
         Add(Types.AmbiguityError, "AmbiguityError",
             "Several C++ functions fit the arguments equally well.",
             Types.OverloadError) &&
         Add(Types.DeductionError, "DeductionError",
             "The arguments of a C++ template cannot be deduced from the "
             "call, or do not fit. `reason` and `parameter` tell why.",
             Types.OverloadError) &&
         Add(Types.InstantiationError, "InstantiationError",
             "A C++ template does not compile with its arguments. "
             "`specialization` is its name and `diagnostics` what the "
             "compiler reported.",
             PyExc_TypeError);
}
