FROM python:3.12-slim

WORKDIR /app
COPY requirements-project.txt ./requirements.txt
RUN pip install --no-cache-dir -r requirements.txt
COPY server_api.py dashboard.html ./

ENV LOGGER_DB=/data/readings.sqlite3
EXPOSE 8000
CMD ["uvicorn", "server_api:app", "--host", "0.0.0.0", "--port", "8000"]
