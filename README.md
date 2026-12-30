# Earnings Event Study · Russell 3000

**How do stocks with high and low EPS surprises perform relative to IWV around earnings?**

I rank Russell 3000 stocks within each sector by their Q2 2026 earnings surprises. The C++17 study compares three groups against the iShares Russell 3000 ETF (IWV) before and after each announcement.

[Study driver](src/EventStudy.cpp) · [Sector ranks](src/Earnings.cpp) · [Event windows](src/Stock.cpp) · [Bootstrap](src/Bootstrap.cpp) · [Offline tests](tests/event_study_test.cpp)

## Research design

1. **Rank within sectors.** Sort the signed `surprise` values from highest to lowest, breaking ties by ticker. Trim `floor(0.02 × sector size)` from each tail. Divide the rest into Beat, Meet and Miss thirds and pool each group across sectors. A positive surprise can still rank in Miss.
2. **Align day 0.** Use the same IWV session for before-market releases and the next session for releases after the close or on non-trading days. Each group needs at least 30 stocks with all `2N + 1` adjusted closes from `−N` to `+N` trading sessions.
3. **Resample whole paths.** Subtract IWV’s daily log return from each stock’s daily log return. Draw 30 stocks per group with replacement 1,000 times (seed `68832026`). Each draw’s daily mean is the average abnormal return (AAR). Its running sum is the cumulative average abnormal return (CAAR).

With `N = 30`, accumulation starts on day −29. To isolate the announcement session through day +5, use **CAAR(+5) − CAAR(−1)**.

The comparison is retrospective. Later reports can change earlier stocks’ ranks, and incomplete price windows drop out after ranking. The reported `t-stat` (`mean / SD`) and bounds (`mean ± 1.96 × SD`) use the sample standard deviation across draws at each event day. The bootstrap ignores clustering by announcement date.

## Run the offline checks

Use Linux, GNU Make, a C++17 compiler and libcurl development headers (`build-essential` and `libcurl4-openssl-dev` on Debian/Ubuntu). Run from the repository root.

```sh
make test
make
./eventstudy --help
```

`make test` checks dates, returns, missing prices and bootstrap statistics without data files or credentials. A passing run prints `Calendar, return and bootstrap checks passed.`

<details>
<summary>Check the full offline workflow with synthetic data (Python 3.8+)</summary>

The example creates a temporary directory with 100 stocks in one sector. All track IWV exactly. After trimming two stocks per tail, the check expects 32 usable stocks per group and zero CAAR. It uses only the Python standard library.

```sh
python3 - <<'PY'
import re
from datetime import date, timedelta
from pathlib import Path
from shutil import copy2
from subprocess import run
from tempfile import TemporaryDirectory

days = [date(2026, 7, 6) + timedelta(days=i + 2 * (i // 5)) for i in range(61)]
stocks = [f"T{i:03d}" for i in range(100)]

with TemporaryDirectory() as tmp:
    root = Path(tmp)
    exe = copy2("./eventstudy", root)

    def write(name, header, rows):
        (root / name).write_text(header + "\n" + "\n".join(rows) + "\n")

    write("Russell3000EarningsAnnouncements_Q2_2026.csv",
          "ticker,date,period_ending,estimate,reported,surprise,surprise%,report_time",
          (f"{t},{days[30]},2026-06-30,1,{1+x/100:.2f},{x/100:.2f},{x},BeforeMarket"
           for x, t in enumerate(stocks, -50)))
    write("sectors.csv", "ticker,sector", (f"{t},Demo" for t in stocks))
    write("prices.csv", "Ticker,Date,Adjusted_close",
          (f"{t},{d},{100+i}" for t in ["IWV"] + stocks for i, d in enumerate(days)))
    result = run([exe, "--offline"], input="1\n30\n5\n6\n",
                 text=True, capture_output=True, check=True)
    print(result.stdout)
    rows = re.findall(r"^(Beat|Meet|Miss) +32 +/ +32 +0\.00000000$", result.stdout, re.M)
    if rows != ["Beat", "Meet", "Miss"]:
        raise SystemExit(result.stderr or "Unexpected group summary")
PY
```

</details>

## Run the study

Supply your own data beside `eventstudy` with these exact headers. All modes require the first two files.

| File | Header |
| --- | --- |
| `Russell3000EarningsAnnouncements_Q2_2026.csv` | `ticker,date,period_ending,estimate,reported,surprise,surprise%,report_time` |
| `sectors.csv` | `ticker,sector` |
| `prices.csv` (local prices) | `Ticker,Date,Adjusted_close` |

Use one event per ticker, `YYYY-MM-DD` dates and numeric EPS fields (`surprise%` without the percent sign). Set `report_time` to `BeforeMarket`, `AfterMarket` or `Unknown`. Include IWV and one positive adjusted close per ticker and date. Replace periods and spaces with hyphens in price symbols.

Run `./eventstudy --offline`, choose **1** and enter `N` from 30 to 60. Check **Usable / Assigned** and mean CAAR at `+N`. This example selects `N = 30`, prints Beat statistics and exits.

```sh
printf '1\n30\n3\n1\n6\n' | ./eventstudy --offline
```

Use **2** for ticker details, **3** for daily statistics (1 Beat, 2 Meet, 3 Miss), **4** for a CAAR plot, **5** for sector counts and **6** to exit. Tables show decimals. The plot shows percentages and requires gnuplot with X11 and a working `DISPLAY`.

### Price sources and replay

- `--offline` uses the snapshot named by `cache/latest.txt` first. With no marker, [MarketData](src/MarketData.cpp) reads `prices.csv`.
- Without a flag, the program can fetch missing symbols from EODHD. It leaves gaps in existing series unfilled.
- `./eventstudy --live` starts a fresh snapshot. Set `EOD_API_TOKEN` or point `EOD_API_TOKEN_FILE` to a private token file.

To replay a run, preserve the input files, `cache/` directory, `N` and timing configuration. Run the same build with `--offline`.

## Optional announcement timing

For `Unknown` report times, the [ONNX model](src/AnnouncementTimingModel.cpp) predicts timing from the ticker alone. The study uses `BeforeMarket` if confidence falls below 65% or inference is unavailable. This can place an after-close release one session early.

Place `announcement_timing_model.onnx` beside the executable. The model must accept a `[1, 1]` string tensor named `ticker` and return an int64 `label` (0 before, 1 after) and two float `probabilities`. Point the build to an ONNX Runtime distribution with `include/` and `lib/`.

```sh
make ONNXRUNTIME_ROOT=/path/to/onnxruntime
make ONNXRUNTIME_ROOT=/path/to/onnxruntime validate-model
```

The [validator](tools/validate_model.cpp) reports coverage, agreement with observed times, failures and a confusion matrix. Training overlap is unknown, so agreement cannot establish out-of-sample accuracy.
