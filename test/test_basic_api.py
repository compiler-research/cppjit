import os
import shutil
import tempfile

import py
from pytest import raises
from support import needs_dictionary, setup_make, soext

# reuse the example01
currpath = py.path.local(__file__).dirpath()
test_dct = str(currpath.join("cpp/example01Dict"))


def setup_module(mod):
    # only test03_add_library_path loads the dictionary
    setup_make("example01", optional=True)


class TestBASICAPI:
    def test01_evaluate(self):
        import cppjit

        # we use evaluate as a way to set these flags in support, for example
        # for IS_CLANG_REPL, etc. let's make sure basic uses work
        out = cppjit.evaluate("""#define TEST01_EVALUATE
                                #ifdef TEST01_EVALUATE
                                    true
                                #else
                                    false
                                #endif""")
        assert out

        cppjit.evaluate("__cplusplus") >= 201100

        x = 42
        assert cppjit.evaluate(str(x)) == x

    def test02_cppdef(self):
        import cppjit

        assert cppjit.cppdef("namespace test02_NS { int x = 42; }")
        assert cppjit.gbl.test02_NS.x == 42

    @needs_dictionary
    def test03_add_library_path(self):
        import cppjit

        with raises(OSError, match="No such directory"):
            cppjit.add_library_path("not/a/real/path")

        # once loaded, the copied library is mapped into the process; Windows
        # then refuses to delete it, which would fail the cleanup
        with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tpath:
            cppjit.add_library_path(tpath)

            # now we should actually see if load library can follow this...
            # first, try to load without moving to directory...
            with raises(RuntimeError, match="Could not load library"):
                cppjit.load_library("test" + soext)

            # then copy to our rpath, and make sure it can be loaded now
            shutil.copyfile(test_dct + soext, tpath + "/test" + soext)
            cppjit.load_library("test" + soext)

    def test03a_load_library_failure_reason(self):
        """load_library reports the loader's failure reason"""

        import cppjit

        with tempfile.TemporaryDirectory() as tpath:
            missing = os.path.join(tpath, "libdlerrmissing.so")
            with raises(RuntimeError, match="libdlerrmissing.*library not found"):
                cppjit.load_library(missing)

            # a truncated ELF header: found on disk, rejected before dlopen
            invalid = os.path.join(tpath, "libdlerrinvalid.so")
            with open(invalid, "wb") as out:
                out.write(b"\x7fELF" + b"\0" * 12)
            with raises(RuntimeError, match="libdlerrinvalid"):
                cppjit.load_library(invalid)

    def test03b_reason_compares_kind_and_number(self, capfd):
        """Reason == reason checks the kind, whichever kind is compared first"""

        import cppjit

        Cpp = cppjit.gbl.Cpp

        def check(why):
            # first: cppyy would reuse this kind's operator== for every other one
            assert not (why == Cpp.UsageError.InvalidArgument)  # also 1
            assert why == Cpp.LookupError.NotFound
            assert Cpp.LookupError.NotFound == why
            assert not (why != Cpp.LookupError.NotFound)
            assert not (Cpp.LookupError.NotFound != why)
            assert why != Cpp.UsageError.InvalidArgument
            assert Cpp.UsageError.InvalidArgument != why
            assert not (why == Cpp.LookupError.Ambiguous)
            # no reason of a kind is 0, as none is
            assert not (why == Cpp.UsageError(0))
            # not a C++ type: cppyy rejects reasonAs before Clang is involved,
            # so stderr stays empty
            for other in (1, None, "x"):
                assert not (why == other)
                assert why != other

        # the reason() of a Result with an Error, a detail::ReasonView
        with tempfile.TemporaryDirectory() as tpath:
            result = Cpp.LoadLibrary(os.path.join(tpath, "libnone.so"), True)
        assert not result.ok()
        # a Result<T> made in C++: on macOS, cppjit does not convert a str
        # to the std::string that LookupDatamember takes
        cppjit.cppdef(
            "Cpp::Result<int> test03b_member() { return Cpp::LookupError::NotFound; }"
        )
        member = cppjit.gbl.test03b_member()
        assert not member.ok()
        assert "::detail::ReasonView<" in type(result.reason()).__cpp_name__
        assert "::Reason<" in type(member.reason()).__cpp_name__
        capfd.readouterr()
        check(result.reason())
        # the reason() of a Result<T>, a Reason
        check(member.reason())
        assert capfd.readouterr().err == ""
        # an enum that is not a reason: reasonAs raises TypeError
        cppjit.cppdef("enum test03b_not_a_reason { test03b_one = 1 };")
        assert not (member.reason() == cppjit.gbl.test03b_one)

    def test04_add_include_path(self):
        import cppjit

        with tempfile.TemporaryDirectory() as tpath:
            cppjit.add_include_path(tpath)

            header = "test_add_include_path.h"
            with open(tpath + "/" + header, "w") as out:
                print("int test04f() { return 42; }", file=out)

            assert cppjit.include(header)
            assert cppjit.gbl.test04f() == 42
