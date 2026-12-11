import tempfile
import unittest
from pathlib import Path

from fastapi.testclient import TestClient

import server_api


class SensorLoggerApiTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp_dir = tempfile.TemporaryDirectory()
        server_api.DB_PATH = Path(self.temp_dir.name) / "test-readings.sqlite3"
        self.client = TestClient(server_api.app)
        self.client.__enter__()

    def tearDown(self) -> None:
        self.client.__exit__(None, None, None)
        self.temp_dir.cleanup()

    def test_health_and_dashboard(self) -> None:
        health = self.client.get("/api/health")
        dashboard = self.client.get("/")

        self.assertEqual(health.status_code, 200)
        self.assertEqual(health.json(), {"status": "ok"})
        self.assertEqual(dashboard.status_code, 200)
        self.assertIn("Temperature trend", dashboard.text)

    def test_batch_upload_is_idempotent(self) -> None:
        reading = {
            "reading_id": "test-reading-1",
            "device_id": "test-device",
            "recorded_at": "2026-12-11T18:00:00+00:00",
            "temperature_c": 24.5,
            "humidity_pct": 52.0,
        }
        first = self.client.post("/api/readings/batch", json={"readings": [reading]})
        retry = self.client.post("/api/readings/batch", json={"readings": [reading]})
        listed = self.client.get("/api/readings?limit=10")

        self.assertEqual(first.status_code, 200)
        self.assertEqual(first.json(), {"accepted": 1, "inserted": 1})
        self.assertEqual(retry.json(), {"accepted": 1, "inserted": 0})
        self.assertEqual(len(listed.json()["readings"]), 1)

    def test_rejects_out_of_range_temperature(self) -> None:
        reading = {
            "reading_id": "test-reading-invalid",
            "device_id": "test-device",
            "recorded_at": "2026-12-11T18:00:00+00:00",
            "temperature_c": 999,
            "humidity_pct": 52.0,
        }
        response = self.client.post("/api/readings/batch", json={"readings": [reading]})
        self.assertEqual(response.status_code, 422)


if __name__ == "__main__":
    unittest.main()
