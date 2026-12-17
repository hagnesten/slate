#include "script/py_modules/py_asyncio/py_asyncio.h"

const char* const script::py_asyncio_source = R"py(
def __load_asyncio():
    class CancelledError(BaseException):
        pass

    class InvalidStateError(Exception):
        pass

    class QueueEmpty(Exception):
        pass

    class QueueFull(Exception):
        pass

    state = {"loop": None, "task": None, "default": None, "serial": 0}

    def get_running_loop():
        if state["loop"] is None:
            raise RuntimeError("no running event loop")
        return state["loop"]

    def get_event_loop():
        if state["loop"] is not None:
            return state["loop"]
        if state["default"] is None:
            state["default"] = _Loop()
        return state["default"]

    def new_event_loop():
        return _Loop()

    def set_event_loop(loop):
        state["default"] = loop

    def current_task(loop=None):
        return state["task"]

    def iscoroutine(thing):
        return type(thing).__name__ == "generator"

    class Handle:
        def __init__(self, callback, args):
            self._callback = callback
            self._args = args
            self._cancelled = False
        def cancel(self):
            self._cancelled = True
        def cancelled(self):
            return self._cancelled
        def _run(self):
            if not self._cancelled:
                self._callback(*self._args)

    class _Loop:
        def __init__(self):
            self._ready = []
            self._timers = []
            self._now = 0.0
            self._serial = 0
            self._closed = False
        def time(self):
            return self._now
        def call_soon(self, callback, *args):
            handle = Handle(callback, args)
            self._ready.append(handle)
            return handle
        def call_later(self, delay, callback, *args):
            return self.call_at(self._now + delay, callback, *args)
        def call_at(self, when, callback, *args):
            handle = Handle(callback, args)
            self._serial += 1
            self._timers.append((when, self._serial, handle))
            self._timers.sort(key=lambda entry: (entry[0], entry[1]))
            return handle
        def create_future(self):
            return Future(self)
        def create_task(self, coro, name=None):
            return Task(coro, self, name)
        def is_closed(self):
            return self._closed
        def is_running(self):
            return state["loop"] is self
        def close(self):
            self._closed = True
        def _run_once(self):
            if not self._ready:
                if not self._timers:
                    return False
                if self._timers[0][0] > self._now:
                    self._now = self._timers[0][0]
            while self._timers and self._timers[0][0] <= self._now:
                self._ready.append(self._timers.pop(0)[2])
            batch = self._ready
            self._ready = []
            for handle in batch:
                handle._run()
            return True
        def run_until_complete(self, future):
            previous = state["loop"]
            state["loop"] = self
            try:
                main = ensure_future(future, self)
                while not main.done():
                    if not self._run_once():
                        raise RuntimeError("Event loop stopped before Future completed.")
            finally:
                state["loop"] = previous
            return main.result()

    class Future:
        def __init__(self, loop=None):
            self._loop = loop if loop is not None else get_event_loop()
            self._state = "PENDING"
            self._result = None
            self._error = None
            self._callbacks = []
        def get_loop(self):
            return self._loop
        def done(self):
            return self._state != "PENDING"
        def cancelled(self):
            return self._state == "CANCELLED"
        def result(self):
            if self._state == "CANCELLED":
                raise CancelledError()
            if self._state == "PENDING":
                raise InvalidStateError("Result is not ready.")
            if self._error is not None:
                raise self._error
            return self._result
        def exception(self):
            if self._state == "CANCELLED":
                raise CancelledError()
            if self._state == "PENDING":
                raise InvalidStateError("Exception is not set.")
            return self._error
        def set_result(self, value):
            if self._state != "PENDING":
                raise InvalidStateError("invalid state")
            self._result = value
            self._state = "FINISHED"
            self._wake()
        def set_exception(self, error):
            if self._state != "PENDING":
                raise InvalidStateError("invalid state")
            if not isinstance(error, BaseException):
                error = error()
            self._error = error
            self._state = "FINISHED"
            self._wake()
        def cancel(self, msg=None):
            if self._state != "PENDING":
                return False
            self._state = "CANCELLED"
            self._wake()
            return True
        def add_done_callback(self, callback):
            if self.done():
                self._loop.call_soon(callback, self)
            else:
                self._callbacks.append(callback)
        def _wake(self):
            callbacks = self._callbacks
            self._callbacks = []
            for callback in callbacks:
                self._loop.call_soon(callback, self)
        def __await__(self):
            if not self.done():
                yield self
            return self.result()
        __iter__ = __await__

    class Task(Future):
        def __init__(self, coro, loop=None, name=None):
            Future.__init__(self, loop)
            state["serial"] += 1
            self._coro = coro
            self._name = name if name is not None else "Task-" + str(state["serial"])
            self._waiting = None
            self._must_cancel = False
            self._loop.call_soon(self._step)
        def get_name(self):
            return self._name
        def set_name(self, value):
            self._name = str(value)
        def get_coro(self):
            return self._coro
        def _step(self, error=None):
            if self.done():
                return
            if self._must_cancel:
                self._must_cancel = False
                error = CancelledError()
            previous = state["task"]
            state["task"] = self
            try:
                if error is not None:
                    got = self._coro.throw(error)
                else:
                    got = self._coro.send(None)
            except StopIteration as stop:
                state["task"] = previous
                Future.set_result(self, stop.value)
                return
            except CancelledError:
                state["task"] = previous
                Future.cancel(self)
                return
            except BaseException as failure:
                state["task"] = previous
                Future.set_exception(self, failure)
                return
            state["task"] = previous
            if isinstance(got, Future):
                self._waiting = got
                got.add_done_callback(self._wakeup)
            elif got is None:
                self._loop.call_soon(self._step)
            else:
                self._loop.call_soon(self._step, RuntimeError("Task got bad yield: " + repr(got)))
        def _wakeup(self, future):
            if future is not self._waiting:
                return
            self._waiting = None
            self._step()
        def cancel(self, msg=None):
            if self.done():
                return False
            if self._waiting is not None and self._waiting.cancel():
                return True
            self._must_cancel = True
            return True

    def ensure_future(thing, loop=None):
        if isinstance(thing, Future):
            return thing
        if loop is None:
            loop = get_event_loop()
        if type(thing).__name__ == "generator":
            return Task(thing, loop)
        method = getattr(thing, "__await__", None)
        if method is None:
            raise TypeError("An asyncio.Future, a coroutine or an awaitable is required")
        def wrap():
            return (yield from method())
        return Task(wrap(), loop)

    def create_task(coro, name=None):
        return Task(coro, get_running_loop(), name)

    def run(main, debug=None):
        if state["loop"] is not None:
            raise RuntimeError("asyncio.run() cannot be called from a running event loop")
        if type(main).__name__ != "generator":
            raise ValueError("a coroutine was expected, got " + repr(main))
        loop = _Loop()
        try:
            return loop.run_until_complete(main)
        finally:
            loop.close()

    class _Skip:
        def __await__(self):
            yield

    def _settle(future, result):
        if not future.done():
            future.set_result(result)

    async def sleep(delay, result=None):
        if delay <= 0:
            await _Skip()
            return result
        loop = get_running_loop()
        future = loop.create_future()
        handle = loop.call_later(delay, _settle, future, result)
        try:
            return await future
        finally:
            handle.cancel()

    def gather(*aws, return_exceptions=False):
        loop = get_event_loop()
        children = [ensure_future(each, loop) for each in aws]
        outer = loop.create_future()
        if not children:
            outer.set_result([])
            return outer
        count = {"left": len(children)}
        def finished(child):
            count["left"] -= 1
            if outer.done():
                return
            if not return_exceptions:
                if child.cancelled():
                    outer.set_exception(CancelledError())
                    return
                if child._error is not None:
                    outer.set_exception(child._error)
                    return
            if count["left"] == 0:
                results = []
                for each in children:
                    if each.cancelled():
                        results.append(CancelledError())
                    elif each._error is not None:
                        results.append(each._error)
                    else:
                        results.append(each._result)
                outer.set_result(results)
        for child in children:
            child.add_done_callback(finished)
        return outer

    async def wait_for(aw, timeout):
        loop = get_running_loop()
        task = ensure_future(aw, loop)
        if timeout is None:
            return await task
        expired = {"hit": False}
        def expire():
            if not task.done():
                expired["hit"] = True
                task.cancel()
        handle = loop.call_later(timeout, expire)
        try:
            return await task
        except CancelledError:
            if expired["hit"]:
                raise TimeoutError()
            raise
        finally:
            handle.cancel()

    class Event:
        def __init__(self):
            self._set = False
            self._waiters = []
        def is_set(self):
            return self._set
        def set(self):
            self._set = True
            waiters = self._waiters
            self._waiters = []
            for future in waiters:
                if not future.done():
                    future.set_result(True)
        def clear(self):
            self._set = False
        async def wait(self):
            if self._set:
                return True
            future = get_running_loop().create_future()
            self._waiters.append(future)
            await future
            return True

    class Lock:
        def __init__(self):
            self._locked = False
            self._waiters = []
        def locked(self):
            return self._locked
        async def acquire(self):
            while self._locked:
                future = get_running_loop().create_future()
                self._waiters.append(future)
                await future
            self._locked = True
            return True
        def release(self):
            if not self._locked:
                raise RuntimeError("Lock is not acquired.")
            self._locked = False
            while self._waiters:
                future = self._waiters.pop(0)
                if not future.done():
                    future.set_result(True)
                    break
        async def __aenter__(self):
            await self.acquire()
            return None
        async def __aexit__(self, kind, error, trace):
            self.release()
            return False

    class Semaphore:
        def __init__(self, value=1):
            if value < 0:
                raise ValueError("Semaphore initial value must be >= 0")
            self._value = value
            self._waiters = []
        def locked(self):
            return self._value == 0
        async def acquire(self):
            while self._value <= 0:
                future = get_running_loop().create_future()
                self._waiters.append(future)
                await future
            self._value -= 1
            return True
        def release(self):
            self._value += 1
            while self._waiters:
                future = self._waiters.pop(0)
                if not future.done():
                    future.set_result(True)
                    break
        async def __aenter__(self):
            await self.acquire()
            return None
        async def __aexit__(self, kind, error, trace):
            self.release()
            return False

    class Queue:
        def __init__(self, maxsize=0):
            self.maxsize = maxsize
            self._items = []
            self._getters = []
            self._putters = []
            self._unfinished = 0
            self._finished = Event()
            self._finished.set()
        def qsize(self):
            return len(self._items)
        def empty(self):
            return not self._items
        def full(self):
            return self.maxsize > 0 and len(self._items) >= self.maxsize
        def _wake(self, waiters):
            while waiters:
                future = waiters.pop(0)
                if not future.done():
                    future.set_result(None)
                    break
        async def put(self, item):
            while self.full():
                future = get_running_loop().create_future()
                self._putters.append(future)
                await future
            self.put_nowait(item)
        def put_nowait(self, item):
            if self.full():
                raise QueueFull()
            self._items.append(item)
            self._unfinished += 1
            self._finished.clear()
            self._wake(self._getters)
        async def get(self):
            while self.empty():
                future = get_running_loop().create_future()
                self._getters.append(future)
                await future
            return self.get_nowait()
        def get_nowait(self):
            if self.empty():
                raise QueueEmpty()
            item = self._items.pop(0)
            self._wake(self._putters)
            return item
        def task_done(self):
            if self._unfinished <= 0:
                raise ValueError("task_done() called too many times")
            self._unfinished -= 1
            if self._unfinished == 0:
                self._finished.set()
        async def join(self):
            if self._unfinished > 0:
                await self._finished.wait()

    return __pymodule__("asyncio", run=run, sleep=sleep, gather=gather, wait_for=wait_for, create_task=create_task, ensure_future=ensure_future, get_running_loop=get_running_loop, get_event_loop=get_event_loop, new_event_loop=new_event_loop, set_event_loop=set_event_loop, current_task=current_task, iscoroutine=iscoroutine, Future=Future, Task=Task, Handle=Handle, Event=Event, Lock=Lock, Semaphore=Semaphore, Queue=Queue, QueueEmpty=QueueEmpty, QueueFull=QueueFull, CancelledError=CancelledError, TimeoutError=TimeoutError, InvalidStateError=InvalidStateError)

__module_asyncio = __load_asyncio()
)py";