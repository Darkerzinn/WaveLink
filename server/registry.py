"""Thread-safe registry of UDP subscribers with inactivity expiry."""
from threading import Lock
from time import monotonic


class SubscriberRegistry:
    def __init__(self, timeout_seconds: float = 30.0, clock=monotonic):
        if timeout_seconds <= 0:
            raise ValueError("timeout_seconds must be positive")
        self.timeout_seconds = timeout_seconds
        self._clock = clock
        self._seen = {}
        self._lock = Lock()

    def register(self, endpoint):
        with self._lock:
            self._seen[tuple(endpoint)] = self._clock()

    def endpoints(self):
        now = self._clock()
        with self._lock:
            self._seen = {addr: seen for addr, seen in self._seen.items()
                          if now - seen < self.timeout_seconds}
            return tuple(self._seen)

    def __len__(self):
        return len(self.endpoints())
