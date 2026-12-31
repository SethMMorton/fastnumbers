from __future__ import annotations

import subprocess
import sys
import sysconfig
from concurrent.futures import ThreadPoolExecutor
from threading import Barrier, Event

import pytest

import fastnumbers

pytestmark = pytest.mark.skipif(
    sysconfig.get_config_var("Py_GIL_DISABLED") != 1,
    reason="requires a free-threaded Python build",
)


def is_gil_enabled() -> bool:
    check_gil = getattr(sys, "_is_gil_enabled", None)
    assert callable(check_gil), "free-threaded Python must provide sys._is_gil_enabled"
    return bool(check_gil())


def test_import_does_not_enable_the_gil() -> None:
    """Confirm importing the extension leaves free-threaded mode enabled."""
    assert not is_gil_enabled()
    assert fastnumbers.try_int("42") == 42


def test_concurrent_first_call_initializes_keyword_cache_safely() -> None:
    """Race the cache's first initialization in a process with a cold cache."""
    script = """
import sys
from concurrent.futures import ThreadPoolExecutor
from threading import Barrier

import fastnumbers

assert not sys._is_gil_enabled()
barrier = Barrier(16)

def convert(_):
    barrier.wait()
    return fastnumbers.try_int("123", base=10)

with ThreadPoolExecutor(max_workers=16) as executor:
    assert list(executor.map(convert, range(16))) == [123] * 16
"""
    # A subprocess ensures earlier tests haven't already initialized the cache.
    subprocess.run([sys.executable, "-c", script], check=True)  # noqa: S603


def test_concurrent_mutable_inputs_are_safe() -> None:
    """Exercise list-item access and bytearray parsing during concurrent writes."""
    items = ["1"] * 32
    data = bytearray(b"1")
    start = Barrier(2)

    def update_inputs() -> None:
        start.wait()
        for value in range(5000):
            items[0] = str(value % 2 + 1)
            data[0] = value % 2 + ord("1")

    def convert_inputs() -> None:
        start.wait()
        for _ in range(500):
            result = fastnumbers.try_int(items, map=list)
            assert len(result) == len(items)
            assert all(value in (1, 2) for value in result)
            assert fastnumbers.try_int(data) in (1, 2)

    with ThreadPoolExecutor(max_workers=2) as executor:
        updater = executor.submit(update_inputs)
        converter = executor.submit(convert_inputs)
        updater.result()
        converter.result()


def test_concurrent_next_calls_are_serialized() -> None:
    """Reject overlapping next() calls instead of racing iterator state."""
    started = Event()
    release = Event()

    class SlowNumber:
        def __int__(self) -> int:
            started.set()
            assert release.wait(timeout=5)
            return 7

    iterator = fastnumbers.try_int([SlowNumber()], map=True)
    with ThreadPoolExecutor(max_workers=1) as executor:
        first_call = executor.submit(next, iterator)
        try:
            assert started.wait(timeout=5)
            with pytest.raises(ValueError, match="already executing"):
                next(iterator)
        finally:
            release.set()
        assert first_call.result(timeout=5) == 7
