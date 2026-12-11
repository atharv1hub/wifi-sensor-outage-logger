from contextlib import asynccontextmanager
import os
import sqlite3
from pathlib import Path
from typing import Any

from fastapi import FastAPI, HTTPException
from fastapi.responses import FileResponse
from pydantic import BaseModel, Field

ROOT = Path(__file__).resolve().parent
DB_PATH = Path(os.getenv("LOGGER_DB", ROOT / "readings.sqlite3"))


def connect_db() -> sqlite3.Connection:
    connection = sqlite3.connect(DB_PATH)
    connection.row_factory = sqlite3.Row
    return connection


@asynccontextmanager
async def lifespan(_: FastAPI):
    with connect_db() as db:
        db.execute("""CREATE TABLE IF NOT EXISTS readings (
            reading_id TEXT PRIMARY KEY,
            device_id TEXT NOT NULL,
            recorded_at TEXT NOT NULL,
            temperature_c REAL NOT NULL,
            humidity_pct REAL,
            received_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        )""")
    yield


app = FastAPI(title="Wi-Fi Outage Sensor Logger", version="1.0.0", lifespan=lifespan)


class Reading(BaseModel):
    reading_id: str = Field(min_length=1, max_length=100)
    device_id: str = Field(min_length=1, max_length=80)
    recorded_at: str = Field(min_length=1, max_length=50)
    temperature_c: float = Field(ge=-80, le=150)
    humidity_pct: float | None = Field(default=None, ge=0, le=100)


class Upload(BaseModel):
    readings: list[Reading] = Field(min_length=1, max_length=100)


@app.get("/")
def dashboard() -> FileResponse:
    return FileResponse(ROOT / "static" / "index.html")


@app.get("/api/readings")
def get_readings(limit: int = 500) -> dict[str, Any]:
    limit = max(1, min(limit, 2000))
    with connect_db() as db:
        rows = db.execute(
            "SELECT reading_id, device_id, recorded_at, temperature_c, humidity_pct "
            "FROM readings ORDER BY recorded_at DESC LIMIT ?", (limit,)
        ).fetchall()
    return {"readings": [dict(row) for row in reversed(rows)]}


@app.post("/api/readings/batch")
def upload_batch(payload: Upload) -> dict[str, int]:
    inserted = 0
    with connect_db() as db:
        for reading in payload.readings:
            result = db.execute(
                "INSERT OR IGNORE INTO readings "
                "(reading_id, device_id, recorded_at, temperature_c, humidity_pct) "
                "VALUES (?, ?, ?, ?, ?)",
                (reading.reading_id, reading.device_id, reading.recorded_at,
                 reading.temperature_c, reading.humidity_pct),
            )
            inserted += result.rowcount
    return {"accepted": len(payload.readings), "inserted": inserted}


@app.get("/api/health")
def health() -> dict[str, str]:
    return {"status": "ok"}
