import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "edge"))

from news2Predictor import StreamingNews2Predictor, VITALS

def never_measured(hours, ranges):
    missing = []
    for name in VITALS:
        if name == "FiO2":
            continue
        low, high = ranges[name]
        if not any(hour.get(name) is not None and low <= hour[name] <= high for hour in hours):
            missing.append(name)
    return missing

def main():
    hours = json.load(sys.stdin)["horas"]
    predictor = StreamingNews2Predictor()
    result = None
    for hour in hours:
        result = predictor.update(hour)
    if result is None:
        result = {"probabilidade": None, "faltando": never_measured(hours, predictor.ranges)}
    json.dump(result, sys.stdout)

if __name__ == "__main__":
    try:
        main()
    except Exception as error:
        print(f"{type(error).__name__}: {error}", file=sys.stderr)
        sys.exit(1)
