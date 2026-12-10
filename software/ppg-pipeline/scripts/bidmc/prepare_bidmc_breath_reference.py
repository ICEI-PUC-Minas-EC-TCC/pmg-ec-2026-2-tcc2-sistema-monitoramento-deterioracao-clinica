import argparse
import sys
from pathlib import Path

import numpy as np
import pandas as pd
import wfdb

from prepare_bidmc_data import TIMESTAMP_BASE, TIMESTAMP_FORMAT, check_rate, find_records

EXPECTED_SIGNAL_RATE_HZ = 125
ANNOTATORS = ("ann1", "ann2")

def instantaneous_rr(breath_times_s):
    times = np.asarray(sorted(breath_times_s))
    if len(times) < 2:
        return np.array([]), np.array([])
    intervals_s = np.diff(times)
    rr_rpm = 60.0 / intervals_s
    return times[1:], rr_rpm

def prepare_record_breath_reference(record_id, raw_dir, out_dir):
    raw_dir = Path(raw_dir)
    signals = wfdb.rdrecord(str(raw_dir / record_id))
    check_rate(signals, EXPECTED_SIGNAL_RATE_HZ, record_id, "sinais", "")
    sample_rate_hz = signals.fs

    ann = wfdb.rdann(str(raw_dir / record_id), "breath")

    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    info = {"record_id": record_id, "sample_rate_hz": sample_rate_hz}
    for annotator in ANNOTATORS:
        samples = [ann.sample[i] for i in range(len(ann.sample)) if ann.aux_note[i] == annotator]
        if len(samples) < 2:
            raise ValueError(f"{record_id}/{annotator}: menos de 2 respiracoes anotadas, nao e possivel "
                              f"calcular nenhuma FR instantanea")

        breath_times_s = np.asarray(sorted(samples)) / sample_rate_hz
        rr_times_s, rr_rpm = instantaneous_rr(breath_times_s)

        offsets = pd.to_timedelta(rr_times_s, unit="s")
        reference_df = pd.DataFrame({
            "timestamp_abs": TIMESTAMP_BASE + offsets,
            "rr_ref": rr_rpm,
        })

        out_path = out_dir / f"{record_id}_reference_breath_{annotator}.csv"
        reference_df.to_csv(out_path, index=False, date_format=TIMESTAMP_FORMAT)

        info[f"{annotator}_n_breaths"] = len(samples)
        info[f"{annotator}_n_instantaneous"] = len(rr_rpm)
        info[f"{annotator}_path"] = out_path

    return info

def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("records", nargs="*",
                         help="registros especificos (ex.: bidmc01 bidmc02); default: todos em --raw-dir")
    parser.add_argument("--raw-dir", default="../../data/bidmc/raw",
                         help="diretorio com os arquivos WFDB brutos (default: ../../data/bidmc/raw)")
    parser.add_argument("--out-dir", default="../../data/bidmc/prepared",
                         help="diretorio de saida (default: ../../data/bidmc/prepared)")
    args = parser.parse_args()

    records = args.records or find_records(args.raw_dir)
    if not records:
        print(f"nenhum registro encontrado em {args.raw_dir}", file=sys.stderr)
        return 1

    print(f"{len(records)} registro(s) a preparar")

    for record_id in records:
        try:
            info = prepare_record_breath_reference(record_id, args.raw_dir, args.out_dir)
        except ValueError as exc:
            print(f"ERRO: {exc}", file=sys.stderr)
            return 1

        print(f"{record_id}: taxa={info['sample_rate_hz']}Hz, "
              f"ann1={info['ann1_n_breaths']} respiracoes ({info['ann1_n_instantaneous']} FR instantaneas), "
              f"ann2={info['ann2_n_breaths']} respiracoes ({info['ann2_n_instantaneous']} FR instantaneas)")

    return 0

if __name__ == "__main__":
    raise SystemExit(main())
