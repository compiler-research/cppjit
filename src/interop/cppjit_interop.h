#ifndef CPPJIT_INTEROP_H
#define CPPJIT_INTEROP_H

#include <CppInterOp/CppInterOpTypes.h>
#include <CppInterOp/Dispatch.h>

// Standard
#include <cassert>
#include <set>
#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>

#include "callcontext.h"

// some more types; assumes cppjit_interop.h follows Python.h
#ifndef PY_LONG_LONG
#ifdef _WIN32
typedef __int64 PY_LONG_LONG;
#else
typedef long long PY_LONG_LONG;
#endif
#endif

#ifndef PY_ULONG_LONG
#ifdef _WIN32
typedef unsigned __int64 PY_ULONG_LONG;
#else
typedef unsigned long long PY_ULONG_LONG;
#endif
#endif

#ifndef PY_LONG_DOUBLE
typedef long double PY_LONG_DOUBLE;
#endif

namespace cppjit::interop {
typedef Cpp::DeclRef TCppScope_t;
typedef Cpp::TypeRef TCppType_t;
typedef Cpp::ObjectRef TCppObject_t;
typedef Cpp::FuncRef TCppMethod_t;
typedef Cpp::InterpRef TInterp_t;
typedef size_t TCppIndex_t;
typedef void* TCppFuncAddr_t;
typedef Cpp::AllocType AllocType;
typedef Cpp::DeallocType DeallocType;

// direct interpreter access -------------------------------------------------
bool Compile(const std::string& code, bool silent = false);
std::string ToString(TCppScope_t klass, TCppObject_t obj);

// name to opaque C++ scope representation -----------------------------------
std::string ResolveName(const std::string& cppitem_name);
TCppType_t ResolveType(TCppType_t cppitem_name);
TCppType_t ResolveEnumReferenceType(TCppType_t type);
TCppType_t ResolveEnumPointerType(TCppType_t type);
TCppType_t GetRealType(TCppType_t type);
TCppType_t GetPointerType(TCppType_t type);
TCppType_t GetReferencedType(TCppType_t type, bool rvalue = false);
std::string ResolveEnum(TCppScope_t enum_scope);
bool IsLValueReferenceType(TCppType_t type);
bool IsRValueReferenceType(TCppType_t type);
bool IsClassType(TCppType_t type);
bool IsIntegerType(TCppType_t type, bool* is_signed = nullptr);
bool IsPointerType(TCppType_t type);
bool IsFunctionPointerType(TCppType_t type);
TCppType_t GetType(const std::string& name, bool enable_slow_lookup = false);
bool AppendTypesSlow(const std::string& name,
                     std::vector<Cpp::TemplateArgInfo>& types,
                     TCppScope_t parent = nullptr);
TCppType_t GetComplexType(const std::string& element_type);
TCppScope_t GetScope(const std::string& scope_name,
                     TCppScope_t parent_scope = TCppScope_t{});
TCppScope_t GetUnderlyingScope(TCppScope_t scope);
TCppScope_t GetFullScope(const std::string& scope_name);
TCppScope_t GetTypeScope(TCppScope_t klass);
TCppScope_t GetNamed(const std::string& scope_name,
                     TCppScope_t parent_scope = TCppScope_t{});
TCppScope_t GetParentScope(TCppScope_t scope);
TCppScope_t GetScopeFromType(TCppType_t type);
TCppType_t GetTypeFromScope(TCppScope_t klass);
TCppScope_t GetGlobalScope();
TCppScope_t GetActualClass(TCppScope_t klass, TCppObject_t obj);
size_t SizeOf(TCppScope_t klass);
size_t SizeOfType(TCppType_t type);

bool IsBuiltin(const std::string& type_name);

bool IsBuiltin(TCppType_t type);

bool IsComplete(TCppScope_t type);

// memory management ---------------------------------------------------------
TCppObject_t Allocate(TCppScope_t scope);
void Deallocate(TCppScope_t scope, TCppObject_t instance);
TCppObject_t Construct(TCppScope_t scope, void* arena = nullptr);
void Destruct(TCppScope_t scope, TCppObject_t instance, size_t count = 0);

// method/function dispatching -----------------------------------------------
void CallV(TCppMethod_t method, TCppObject_t self, size_t nargs, void* args);
unsigned char CallB(TCppMethod_t method, TCppObject_t self, size_t nargs,
                    void* args);
char CallC(TCppMethod_t method, TCppObject_t self, size_t nargs, void* args);
short CallH(TCppMethod_t method, TCppObject_t self, size_t nargs, void* args);
int CallI(TCppMethod_t method, TCppObject_t self, size_t nargs, void* args);
long CallL(TCppMethod_t method, TCppObject_t self, size_t nargs, void* args);
PY_LONG_LONG CallLL(TCppMethod_t method, TCppObject_t self, size_t nargs,
                    void* args);
float CallF(TCppMethod_t method, TCppObject_t self, size_t nargs, void* args);
double CallD(TCppMethod_t method, TCppObject_t self, size_t nargs, void* args);
PY_LONG_DOUBLE CallLD(TCppMethod_t method, TCppObject_t self, size_t nargs,
                      void* args);

void* CallR(TCppMethod_t method, TCppObject_t self, size_t nargs, void* args);
char* CallS(TCppMethod_t method, TCppObject_t self, size_t nargs, void* args,
            size_t* length);
TCppObject_t CallConstructor(TCppMethod_t method, TCppScope_t klass,
                             size_t nargs, void* args);
void CallDestructor(TCppScope_t type, TCppObject_t self);
TCppObject_t CallO(TCppMethod_t method, TCppObject_t self, size_t nargs,
                   void* args, TCppType_t result_type);

TCppFuncAddr_t GetFunctionAddress(TCppMethod_t method,
                                  bool check_enabled = true);

// handling of function argument buffer --------------------------------------
void* AllocateFunctionArgs(size_t nargs);
void DeallocateFunctionArgs(void* args);
size_t GetFunctionArgSizeof();
size_t GetFunctionArgTypeoffset();

// scope reflection information ----------------------------------------------
bool IsNamespace(TCppScope_t scope);
bool IsClass(TCppScope_t scope);
bool IsTemplate(TCppScope_t scope);
bool IsTemplateInstantiation(TCppScope_t scope);
bool IsTypedefed(TCppScope_t scope);
bool IsAbstract(TCppScope_t scope);
bool IsEnumScope(TCppScope_t scope);
bool IsEnumConstant(TCppScope_t scope);
bool IsEnumType(TCppType_t type);
bool IsAggregate(TCppScope_t type);
bool IsDefaultConstructable(TCppScope_t scope);
bool IsVariable(TCppScope_t scope);

void GetAllCppNames(TCppScope_t scope, std::set<std::string>& cppnames);

// namespace reflection information ------------------------------------------
std::vector<TCppScope_t> GetUsingNamespaces(TCppScope_t);

// class reflection information ----------------------------------------------
std::string GetFinalName(TCppScope_t type);
std::string GetScopedFinalName(TCppScope_t type);
bool HasVirtualDestructor(TCppScope_t type);
TCppIndex_t GetNumBases(TCppScope_t klass);
TCppIndex_t GetNumBasesLongestBranch(TCppScope_t klass);
std::string GetBaseName(TCppScope_t klass, TCppIndex_t ibase);
TCppScope_t GetBaseScope(TCppScope_t klass, TCppIndex_t ibase);
bool IsSubclass(TCppScope_t derived, TCppScope_t base);
bool IsSmartPtr(TCppScope_t klass);
bool GetSmartPtrInfo(TCppScope_t klass, TCppScope_t* raw, TCppMethod_t* deref);
// calculate offsets between declared and actual type, up-cast: direction > 0;
// down-cast: direction < 0
ptrdiff_t GetBaseOffset(TCppScope_t derived, TCppScope_t base,
                        TCppObject_t address, int direction,
                        bool rerror = false);

// method/function reflection information ------------------------------------
void GetClassMethods(TCppScope_t scope, std::vector<TCppMethod_t>& methods);
std::vector<TCppMethod_t> GetMethodsFromName(TCppScope_t scope,
                                             const std::string& name);
std::string GetName(TCppScope_t);
std::string GetFullName(TCppScope_t);
TCppType_t GetMethodReturnType(TCppMethod_t);
std::string GetMethodReturnTypeAsString(TCppMethod_t);
TCppIndex_t GetMethodNumArgs(TCppMethod_t);
TCppIndex_t GetMethodReqArgs(TCppMethod_t);
std::string GetMethodArgName(TCppMethod_t, TCppIndex_t iarg);
TCppType_t GetMethodArgType(TCppMethod_t, TCppIndex_t iarg);
TCppIndex_t CompareMethodArgType(TCppMethod_t, TCppIndex_t iarg,
                                 const std::string& req_type);
std::string GetMethodArgTypeAsString(TCppMethod_t method, TCppIndex_t iarg);
std::string GetMethodArgCanonTypeAsString(TCppMethod_t method,
                                          TCppIndex_t iarg);
std::string GetMethodArgDefault(TCppMethod_t, TCppIndex_t iarg);
std::string GetMethodSignature(TCppMethod_t, bool show_formal_args,
                               TCppIndex_t max_args = (TCppIndex_t)-1);
bool IsFunctionType(TCppType_t typ);
TCppType_t GetFnTypeFromStdFn(TCppType_t fn_type);
void GetFnTypeSig(TCppType_t fn_type, std::vector<TCppType_t>& arg_types);
/// Spells out a function type, or a pointer or reference to one, as the
/// return type and the parenthesized argument list, e.g. "int" and
/// "(double, const char *)"; the argument list is formatted as by
/// GetMethodSignature(). Member function pointers are not function pointers
/// and are rejected.
/// \returns false if \p fn_type is not a function (pointer) type.
bool GetFnTypeSigAsString(TCppType_t fn_type, std::string& ret_type,
                          std::string& signature);
bool IsSameType(TCppType_t typ1, TCppType_t typ2);
bool IsSimilarFnTypes(TCppType_t typ1, TCppType_t typ2);
std::string GetDoxygenComment(TCppScope_t scope, bool strip_markers = true);
bool IsConstMethod(TCppMethod_t);
AllocType IsAllocator(TCppMethod_t);
bool IsDeallocator(TCppMethod_t, std::vector<DeallocType>& VPP);
// Templated method/function reflection information
// ------------------------------------
void GetTemplatedMethods(TCppScope_t scope, std::vector<TCppMethod_t>& methods);
TCppIndex_t GetNumTemplatedMethods(TCppScope_t scope,
                                   bool accept_namespace = false);
std::string GetTemplatedMethodName(TCppScope_t scope, TCppIndex_t imeth);
bool ExistsMethodTemplate(TCppScope_t scope, const std::string& name);
bool IsTemplatedMethod(TCppMethod_t method);
bool IsStaticTemplate(TCppScope_t scope, const std::string& name);
TCppMethod_t GetMethodTemplate(TCppScope_t scope, const std::string& name,
                               const std::string& proto);
void GetClassOperators(TCppScope_t klass, const std::string& opname,
                       std::vector<TCppMethod_t>& operators);
TCppMethod_t GetGlobalOperator(TCppScope_t scope, const std::string& lc,
                               const std::string& rc, const std::string& op);

// method properties ---------------------------------------------------------
bool IsDeletedMethod(TCppMethod_t method);
bool IsPublicMethod(TCppMethod_t method);
bool IsProtectedMethod(TCppMethod_t method);
bool IsPrivateMethod(TCppMethod_t method);
bool IsConstructor(TCppMethod_t method);
bool IsDestructor(TCppMethod_t method);
bool IsStaticMethod(TCppMethod_t method);
bool IsExplicit(TCppMethod_t method);

// data member reflection information ----------------------------------------
void GetDatamembers(TCppScope_t scope, std::vector<TCppScope_t>& datamembers);
bool IsLambdaClass(TCppType_t type);
TCppScope_t WrapLambdaFromVariable(TCppScope_t var);
TCppMethod_t AdaptFunctionForLambdaReturn(TCppMethod_t fn);
TCppType_t GetDatamemberType(TCppScope_t data);
std::string GetDatamemberTypeAsString(TCppScope_t var);
std::string GetTypeAsString(TCppType_t type);
intptr_t GetDatamemberOffset(TCppScope_t var, TCppScope_t klass = nullptr);
bool CheckDatamember(TCppScope_t scope, const std::string& name);

// // data member properties
// ----------------------------------------------------
bool IsPublicData(TCppScope_t var);
bool IsProtectedData(TCppScope_t var);
bool IsPrivateData(TCppScope_t var);
bool IsStaticDatamember(TCppScope_t var);
bool IsConstVar(TCppScope_t var);
TCppMethod_t ReduceReturnType(TCppMethod_t fn, TCppType_t reduce);
std::vector<long int> GetDimensions(TCppType_t type);

// enum properties -----------------------------------------------------------
std::vector<TCppScope_t> GetEnumConstants(TCppScope_t scope);
TCppType_t GetEnumConstantType(TCppScope_t scope);
long long GetEnumDataValue(TCppScope_t scope);

TCppScope_t InstantiateTemplate(TCppScope_t tmpl, Cpp::TemplateArgInfo* args,
                                size_t args_size);

void DumpScope(TCppScope_t scope);
} // namespace cppjit::interop

#endif // !CPPJIT_INTEROP_H
