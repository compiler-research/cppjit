"""The Python exceptions of the errors of CppInterOp that cppjit raises.

cppjit raises an error of CppInterOp at one place, src/cpyrt/Py.cxx, as the
exception of its kind, with what C++ knows about it as attributes.
"""

from pytest import raises


class TestERRORS:
    def setup_class(cls):
        import cppjit

        cppjit.cppdef(
            """\
namespace boundary {
template <class T> struct Bad { typename T::type x; };
template <class T> int same(T, T) { return 0; }
template <class T> int pick(T, int) { return 1; }
template <class T> int pick(int, T) { return 2; }
template <class T> int deleted(T) = delete;
template <int N> struct Fixed {};
}"""
        )

    def test01_exception_classes(self):
        """the classes of the errors of CppInterOp are TypeErrors"""

        import cppjit

        assert issubclass(cppjit.OverloadError, TypeError)
        assert issubclass(cppjit.AmbiguityError, cppjit.OverloadError)
        assert issubclass(cppjit.DeductionError, cppjit.OverloadError)
        assert issubclass(cppjit.InstantiationError, TypeError)
        assert not issubclass(cppjit.InstantiationError, cppjit.OverloadError)

    def test02_overload_error(self):
        """no template fits: each candidate and why"""

        import cppjit

        with raises(cppjit.OverloadError) as e:
            cppjit.gbl.boundary.pick.__overload__("int, int", "void")
        assert type(e.value) is cppjit.OverloadError
        assert e.value.reason == "no_match"
        signatures = [c.signature for c in e.value.candidates]
        assert signatures == [
            "int boundary::pick(T, int)",
            "int boundary::pick(int, T)",
        ]
        assert all(c.reason == "substitution" for c in e.value.candidates)
        assert not hasattr(e.value, "parameter")

    def test03_call_keeps_the_class(self):
        """a call of a template raises the class of why it does not resolve

        SetDetailedException raises the collected errors as one, and
        raiseCollected copies the first error's __dict__, its attributes;
        see also test_templates.py's test44."""

        import cppjit

        boundary = cppjit.gbl.boundary
        with raises(cppjit.AmbiguityError) as e:
            boundary.pick(1, 1)
        assert "ambiguous call" in str(e.value)
        assert e.value.reason == "ambiguous"
        assert len(e.value.candidates) == 2
        assert all(c.reason == "viable" for c in e.value.candidates)
        assert all(c.detail is None for c in e.value.candidates)
        with raises(cppjit.OverloadError) as e:
            boundary.deleted(1)
        assert type(e.value) is cppjit.OverloadError
        assert "call to a deleted function" in str(e.value)
        assert e.value.reason == "deleted"
        assert [c.reason for c in e.value.candidates] == ["deleted"]

    def test04_context_of_a_new_exception(self):
        """an exception that cppjit makes has the one being handled as context"""

        import cppjit

        try:
            raise KeyError("handled")
        except KeyError:
            with raises(cppjit.DeductionError) as e:
                cppjit.gbl.boundary.same.__overload__(("int", "void"))
        assert isinstance(e.value.__context__, KeyError)
        assert e.value.__cause__ is None

    def test05_failing_repr_is_raised(self):
        """a CPython call that fails while the exception is made is raised"""

        import cppjit

        # str() gives the value of the template argument; only the text of
        # the exception needs repr()
        class NoRepr(int):
            def __str__(self):
                return "1"

            def __repr__(self):
                raise ValueError("no repr")

        # Bad takes a type, not a value: the instantiation fails
        with raises(ValueError, match="^no repr$"):
            cppjit.gbl.boundary.Bad[NoRepr(1)]

    def test06_kind_without_a_class(self):
        """an error of a kind without a class of its own is a TypeError"""

        import cppjit

        # 1.5 is not an integer: CppInterOp refuses the argument, a UsageError
        with raises(TypeError) as e:
            cppjit.gbl.boundary.Fixed[1.5]
        assert type(e.value) is TypeError
        msg = str(e.value)
        assert msg.startswith("Template instantiation failed: 'boundary::Fixed'")
        assert msg.endswith(": invalid argument")

    def test07_pickle(self):
        """an exception and its records survive pickle, as for multiprocessing"""

        import pickle

        import cppjit

        with raises(cppjit.OverloadError) as e:
            cppjit.gbl.boundary.pick.__overload__("int, int", "void")
        copy = pickle.loads(pickle.dumps(e.value))
        assert type(copy) is cppjit.OverloadError
        assert str(copy) == str(e.value)
        assert copy.candidates == e.value.candidates
        assert isinstance(copy.candidates[0], cppjit.Candidate)

        with raises(cppjit.InstantiationError) as e:
            cppjit.gbl.boundary.Bad[int]
        assert e.value.diagnostics
        copy = pickle.loads(pickle.dumps(e.value))
        assert copy.diagnostics == e.value.diagnostics
        assert isinstance(copy.diagnostics[0], cppjit.Diagnostic)
