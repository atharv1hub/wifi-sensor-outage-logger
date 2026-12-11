"""Send simulated temperature and humidity readings to the logger API."""

import argparse
import json
import math
import random
import time
import uuid
from datetime import datetime, timezone
from urllib.error import HTTPError, URLError
from urllib.request import Request, urlopen


def make_reading(index: int, device_id: str, rng: random.Random) -> dict[str, object]:
    temperature = 24.0 + math.sin(index / 3) * 1.5 + rng.uniform(-0.25, 0.25)
    humidity = 52.0 - math.sin(index / 3) * 3 + rng.uniform(-1.0, 1.0)
    return {
        "reading_id": uuid.uuid4().hex,
        "device_id": device_id,
        "recorded_at": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "temperature_c": round(temperature, 2),
        "humidity_pct": round(humidity, 2),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--url", default="http://127.0.0.1:8000/api/readings/batch")
    parser.add_argument("--device-id", default="simulated-esp32")
    parser.add_argument("--count", type=int, default=10)
    parser.add_argument("--interval", type=float, default=1.0, help="Seconds between readings")
    parser.add_argument("--seed", type=int, default=None, help="Optional random seed for repeatable values")
    args = parser.parse_args()
    if args.count < 1 or args.count > 1000:
        parser.error("--count must be between 1 and 1000")
    if args.interval < 0:
        parser.error("--interval must be zero or greater")

    rng = random.Random(args.seed)
    for index in range(args.count):
        reading = make_reading(index, args.device_id, rng)
        payload = json.dumps({"readings": [reading]}).encode("utf-8")
        request = Request(args.url, data=payload, headers={"Content-Type": "application/json"}, method="POST")
        try:
            with urlopen(request, timeout=10) as response:
                result = json.loads(response.read())
                print(f"{reading['recorded_at']}  {reading['temperature_c']} °C  "
                      f"{reading['humidity_pct']}% RH  accepted={result['accepted']}")
        except (HTTPError, URLError, TimeoutError) as error:
            print(f"Upload failed for reading {reading['reading_id']}: {error}")
            return 1
        if index + 1 < args.count:
            time.sleep(args.interval)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
