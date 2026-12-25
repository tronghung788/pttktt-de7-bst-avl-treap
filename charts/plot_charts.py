#!/usr/bin/env python3
"""
Script ve do thi do phuc tap (thoi gian va chieu cao) cho de tai:
  De 7: Cay nhi phan tim kiem va cay can bang (BST, AVL, Treap)

Doc du lieu truc tiep tu file CSV benchmark (uu tien tests/tests_benchmark_results.csv,
fallback sang BaiTapLon/BaiTapLon/benchmark_results.csv) va xuat ca anh PNG (300 DPI)
lan PDF vector vao thu muc charts/.
"""

from __future__ import annotations

import argparse
import csv
import math
from pathlib import Path
from typing import Dict, List, Tuple

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.ticker as ticker
import numpy as np

# Cau hinh giao dien & font ho tro tieng Viet co dau
plt.rcParams.update({
    "font.family": "DejaVu Sans",
    "font.size": 10,
    "axes.titlesize": 11.5,
    "axes.titleweight": "bold",
    "axes.labelsize": 10.5,
    "legend.fontsize": 8.5,
    "figure.titlesize": 13.5,
    "figure.titleweight": "bold",
    "axes.grid": True,
    "grid.alpha": 0.28,
    "grid.linestyle": "--",
    "axes.spines.top": False,
    "axes.spines.right": False,
})

TREE_ORDER = ["BST", "AVL", "Treap"]
TREE_STYLE = {
    "BST":   {"color": "#D62728", "marker": "o", "label": "BST"},
    "AVL":   {"color": "#1F77B4", "marker": "s", "label": "AVL"},
    "Treap": {"color": "#2CA02C", "marker": "^", "label": "Treap"},
}

SCENARIO_LABELS = {
    "Ngau nhien": "Ngẫu nhiên (RandomPerm)",
    "Tang dan":   "Tăng dần (SortedAsc)",
    "Giam dan":   "Giảm dần (SortedDesc)",
}
SCENARIO_STYLE = {
    "Ngau nhien": {"color": "#1F77B4", "marker": "o", "linestyle": "-"},
    "Tang dan":   {"color": "#D62728", "marker": "s", "linestyle": "-"},
    "Giam dan":   {"color": "#FF7F0E", "marker": "^", "linestyle": "--"},
}
PREFERRED_SCENARIOS = ["Ngau nhien", "Tang dan", "Giam dan"]

REQUIRED_COLUMNS = {
    "n",
    "log2n",
    "KichBan",
    "LoaiCay",
    "SoLanLap",
    "ChieuCao_TB",
    "DoLechChuan_H",
    "h_div_log2n",
    "ThoiGian_TB_ms",
    "DoLechChuan_T_ms",
    "HopLe",
}


def find_default_csv(script_dir: Path) -> Path:
    root = script_dir.parent
    candidates = [
        root / "tests" / "tests_benchmark_results.csv",
        root / "BaiTapLon" / "BaiTapLon" / "benchmark_results.csv",
    ]
    for path in candidates:
        if path.exists():
            return path
    raise FileNotFoundError(
        "Khong tim thay file CSV ket qua benchmark. "
        "Hay chay .\\tests\\run_tests_benchmark.exe hoac truyen --csv <duong_dan>."
    )


def load_benchmark_csv(csv_path: Path) -> Tuple[List[dict], List[int], List[str]]:
    rows: List[dict] = []
    invalid_rows = 0
    with csv_path.open("r", encoding="utf-8-sig", newline="") as f:
        # Bo qua cac dong trong do nguoi dung format thu cong
        non_empty = (line for line in f if line.strip())
        reader = csv.DictReader(non_empty)
        if not reader.fieldnames:
            raise ValueError(f"File CSV rong: {csv_path}")
        missing = REQUIRED_COLUMNS - {col.strip() for col in reader.fieldnames}
        if missing:
            raise ValueError(f"File CSV thieu cot: {sorted(missing)}")

        for raw in reader:
            row = {
                "n": int(raw["n"].strip()),
                "log2n": float(raw["log2n"].strip()),
                "scenario": raw["KichBan"].strip(),
                "tree": raw["LoaiCay"].strip(),
                "runs": int(raw["SoLanLap"].strip()),
                "avg_h": float(raw["ChieuCao_TB"].strip()),
                "std_h": float(raw["DoLechChuan_H"].strip()),
                "ratio": float(raw["h_div_log2n"].strip()),
                "avg_t": float(raw["ThoiGian_TB_ms"].strip()),
                "std_t": float(raw["DoLechChuan_T_ms"].strip()),
                "valid": raw["HopLe"].strip().upper() == "TRUE",
            }
            if not row["valid"]:
                invalid_rows += 1
            rows.append(row)

    if not rows:
        raise ValueError(f"Khong co du lieu hop le trong {csv_path}")
    if invalid_rows > 0:
        print(f"[CANH BAO] Co {invalid_rows} dong trong CSV co HopLe = FALSE!")

    sizes = sorted({r["n"] for r in rows})
    found_scenarios = {r["scenario"] for r in rows}
    scenarios = [s for s in PREFERRED_SCENARIOS if s in found_scenarios]
    scenarios.extend(sorted(found_scenarios - set(scenarios)))
    return rows, sizes, scenarios


def get_series(rows: List[dict], tree: str, scenario: str) -> Dict[str, np.ndarray]:
    sub = sorted(
        (r for r in rows if r["tree"] == tree and r["scenario"] == scenario),
        key=lambda r: r["n"],
    )
    return {
        "n": np.array([r["n"] for r in sub], dtype=float),
        "log2n": np.array([r["log2n"] for r in sub], dtype=float),
        "avg_h": np.array([r["avg_h"] for r in sub], dtype=float),
        "std_h": np.array([r["std_h"] for r in sub], dtype=float),
        "ratio": np.array([r["ratio"] for r in sub], dtype=float),
        "avg_t": np.array([r["avg_t"] for r in sub], dtype=float),
        "std_t": np.array([r["std_t"] for r in sub], dtype=float),
    }


def fit_scale(n_vals: np.ndarray, y_vals: np.ndarray, basis_fn) -> float:
    """Khop he so ti le c bang binh phuong toi thieu (uu tien n >= 2500 de giam nhieu timer)."""
    mask = n_vals >= 2500
    if int(np.sum(mask)) < 2:
        mask = np.ones_like(n_vals, dtype=bool)
    f_vals = basis_fn(n_vals[mask])
    y_sub = y_vals[mask]
    denom = float(np.dot(f_vals, f_vals))
    if denom <= 0.0:
        return 0.0
    return max(0.0, float(np.dot(y_sub, f_vals) / denom))


def format_n_label(x: float, _pos=None) -> str:
    if x >= 1000:
        k = x / 1000.0
        if abs(k - round(k)) < 1e-6:
            return f"{int(round(k))}k"
        return f"{k:g}k"
    return f"{int(round(x))}"


def apply_n_ticks(ax, sizes: List[int], log_x: bool = True) -> None:
    if log_x:
        ax.set_xscale("log")
        ax.set_xticks(sizes)
        ax.xaxis.set_minor_locator(ticker.NullLocator())
        ax.xaxis.set_major_formatter(ticker.FuncFormatter(format_n_label))
    else:
        ax.xaxis.set_major_formatter(ticker.FuncFormatter(format_n_label))


def format_coeff(c: float) -> str:
    if c == 0:
        return "0"
    exp = int(math.floor(math.log10(abs(c))))
    mant = c / (10 ** exp)
    return f"{mant:.2f}\\times 10^{{{exp}}}"


def save_fig(fig, out_dir: Path, stem: str) -> None:
    png_path = out_dir / f"{stem}.png"
    pdf_path = out_dir / f"{stem}.pdf"
    fig.savefig(png_path, dpi=300, bbox_inches="tight")
    fig.savefig(pdf_path, bbox_inches="tight")
    plt.close(fig)
    print(f"  + Da xuat: {png_path.name} & {pdf_path.name}")


def plot_bst(rows: List[dict], sizes: List[int], scenarios: List[str], out_dir: Path) -> None:
    fig, (ax_h, ax_t) = plt.subplots(1, 2, figsize=(13.2, 5.2))
    n_grid = np.geomspace(min(sizes), max(sizes), 200)

    for sc in scenarios:
        s = get_series(rows, "BST", sc)
        if len(s["n"]) == 0:
            continue
        st = SCENARIO_STYLE.get(sc, {"color": "#7F7F7F", "marker": "d", "linestyle": "-"})
        label = SCENARIO_LABELS.get(sc, sc)
        ax_h.errorbar(
            s["n"], s["avg_h"], yerr=s["std_h"],
            color=st["color"], marker=st["marker"], linestyle=st["linestyle"],
            linewidth=1.9, markersize=5.5, capsize=3, label=f"Thực nghiệm: {label}",
        )
        ax_t.errorbar(
            s["n"], s["avg_t"], yerr=s["std_t"],
            color=st["color"], marker=st["marker"], linestyle=st["linestyle"],
            linewidth=1.9, markersize=5.5, capsize=3, label=f"Thực nghiệm: {label}",
        )

    # Duong ly thuyet chieu cao
    ax_h.plot(n_grid, np.log2(n_grid), color="#333333", linestyle=":", linewidth=1.6,
              label=r"Lý thuyết cân bằng: $\log_2 n$")
    ax_h.plot(n_grid, n_grid - 1.0, color="#8C1515", linestyle="-.", linewidth=1.4,
              label=r"Lý thuyết suy biến: $n - 1$")
    ax_h.set_yscale("log")
    apply_n_ticks(ax_h, sizes, log_x=True)
    ax_h.set_xlabel("Kích thước đầu vào $n$ (số khóa, thang log)")
    ax_h.set_ylabel("Chiều cao trung bình $h$ (thang log)")
    ax_h.set_title("Chiều cao cây BST theo $n$")
    ax_h.legend(loc="best", frameon=True, framealpha=0.92)

    # Duong ly thuyet thoi gian cho BST
    s_rand = get_series(rows, "BST", "Ngau nhien")
    if len(s_rand["n"]) > 0:
        c_nlogn = fit_scale(s_rand["n"], s_rand["avg_t"], lambda x: x * np.log2(x))
        ax_t.plot(
            n_grid, c_nlogn * n_grid * np.log2(n_grid),
            color="#0B4F6C", linestyle=":", linewidth=1.6,
            label=rf"Khớp $O(n\log_2 n)$ ($c={format_coeff(c_nlogn)}$)",
        )
    s_asc = get_series(rows, "BST", "Tang dan")
    if len(s_asc["n"]) > 0:
        c_n2 = fit_scale(s_asc["n"], s_asc["avg_t"], lambda x: x * x)
        ax_t.plot(
            n_grid, c_n2 * n_grid * n_grid,
            color="#660000", linestyle="-.", linewidth=1.5,
            label=rf"Khớp $O(n^2)$ ($c={format_coeff(c_n2)}$)",
        )
    ax_t.set_yscale("log")
    apply_n_ticks(ax_t, sizes, log_x=True)
    y_min, y_max = ax_t.get_ylim()
    ax_t.set_ylim(y_min, y_max * 2.2)
    ax_t.set_xlabel("Kích thước đầu vào $n$ (số khóa, thang log)")
    ax_t.set_ylabel("Thời gian chèn trung bình (ms, thang log)")
    ax_t.set_title("Thời gian chèn $n$ khóa vào BST")
    ax_t.legend(loc="upper left", frameon=True, framealpha=0.92)

    fig.suptitle("Phân tích độ phức tạp thực nghiệm — Cây BST (kèm đường lý thuyết)", y=0.98)
    fig.tight_layout(rect=[0, 0, 1, 0.93])
    save_fig(fig, out_dir, "01_bst_complexity")


def plot_avl(rows: List[dict], sizes: List[int], scenarios: List[str], out_dir: Path) -> None:
    fig, (ax_h, ax_t) = plt.subplots(1, 2, figsize=(13.2, 5.2))
    n_grid = np.geomspace(min(sizes), max(sizes), 200)

    for sc in scenarios:
        s = get_series(rows, "AVL", sc)
        if len(s["n"]) == 0:
            continue
        st = SCENARIO_STYLE.get(sc, {"color": "#7F7F7F", "marker": "d", "linestyle": "-"})
        label = SCENARIO_LABELS.get(sc, sc)
        ax_h.errorbar(
            s["n"], s["avg_h"], yerr=s["std_h"],
            color=st["color"], marker=st["marker"], linestyle=st["linestyle"],
            linewidth=1.9, markersize=5.5, capsize=3, label=f"Thực nghiệm: {label}",
        )
        ax_t.errorbar(
            s["n"], s["avg_t"], yerr=s["std_t"],
            color=st["color"], marker=st["marker"], linestyle=st["linestyle"],
            linewidth=1.9, markersize=5.5, capsize=3, label=f"Thực nghiệm: {label}",
        )

    ax_h.plot(n_grid, np.log2(n_grid), color="#333333", linestyle=":", linewidth=1.6,
              label=r"Tham chiếu: $\log_2 n$")
    ax_h.plot(n_grid, 1.44 * np.log2(n_grid + 2.0) - 0.328, color="#6A3D9A", linestyle="-.",
              linewidth=1.5, label=r"Cận trên AVL: $1.44\log_2(n+2)-0.328$")
    apply_n_ticks(ax_h, sizes, log_x=True)
    ax_h.set_xlabel("Kích thước đầu vào $n$ (số khóa, thang log)")
    ax_h.set_ylabel("Chiều cao trung bình $h$")
    ax_h.set_title("Chiều cao cây AVL theo $n$")
    ax_h.legend(loc="best", frameon=True, framealpha=0.92)

    s_rand = get_series(rows, "AVL", "Ngau nhien")
    if len(s_rand["n"]) > 0:
        c_nlogn = fit_scale(s_rand["n"], s_rand["avg_t"], lambda x: x * np.log2(x))
        ax_t.plot(
            n_grid, c_nlogn * n_grid * np.log2(n_grid),
            color="#0B4F6C", linestyle=":", linewidth=1.7,
            label=rf"Khớp $O(n\log_2 n)$ ($c={format_coeff(c_nlogn)}$)",
        )
    s_asc = get_series(rows, "AVL", "Tang dan")
    if len(s_asc["n"]) > 0:
        c_nlogn_sorted = fit_scale(s_asc["n"], s_asc["avg_t"], lambda x: x * np.log2(x))
        ax_t.plot(
            n_grid, c_nlogn_sorted * n_grid * np.log2(n_grid),
            color="#660000", linestyle="-.", linewidth=1.4,
            label=rf"Khớp $O(n\log_2 n)$ tăng dần ($c={format_coeff(c_nlogn_sorted)}$)",
        )
    ax_t.set_yscale("log")
    apply_n_ticks(ax_t, sizes, log_x=True)
    ax_t.set_xlabel("Kích thước đầu vào $n$ (số khóa, thang log)")
    ax_t.set_ylabel("Thời gian chèn trung bình (ms, thang log)")
    ax_t.set_title("Thời gian chèn $n$ khóa vào AVL")
    ax_t.legend(loc="upper left", frameon=True, framealpha=0.92)

    fig.suptitle("Phân tích độ phức tạp thực nghiệm — Cây AVL (kèm đường lý thuyết)", y=0.98)
    fig.tight_layout(rect=[0, 0, 1, 0.93])
    save_fig(fig, out_dir, "02_avl_complexity")


def plot_treap(rows: List[dict], sizes: List[int], scenarios: List[str], out_dir: Path) -> None:
    fig, (ax_h, ax_t) = plt.subplots(1, 2, figsize=(13.2, 5.2))
    n_grid = np.geomspace(min(sizes), max(sizes), 200)

    for sc in scenarios:
        s = get_series(rows, "Treap", sc)
        if len(s["n"]) == 0:
            continue
        st = SCENARIO_STYLE.get(sc, {"color": "#7F7F7F", "marker": "d", "linestyle": "-"})
        label = SCENARIO_LABELS.get(sc, sc)
        ax_h.errorbar(
            s["n"], s["avg_h"], yerr=s["std_h"],
            color=st["color"], marker=st["marker"], linestyle=st["linestyle"],
            linewidth=1.9, markersize=5.5, capsize=3, label=f"Thực nghiệm: {label}",
        )
        ax_t.errorbar(
            s["n"], s["avg_t"], yerr=s["std_t"],
            color=st["color"], marker=st["marker"], linestyle=st["linestyle"],
            linewidth=1.9, markersize=5.5, capsize=3, label=f"Thực nghiệm: {label}",
        )

    ax_h.plot(n_grid, np.log2(n_grid), color="#333333", linestyle=":", linewidth=1.6,
              label=r"Tham chiếu: $\log_2 n$")
    s_rand = get_series(rows, "Treap", "Ngau nhien")
    if len(s_rand["n"]) > 0:
        c_h = fit_scale(s_rand["n"], s_rand["avg_h"], lambda x: np.log2(x))
        ax_h.plot(n_grid, c_h * np.log2(n_grid), color="#1B5E20", linestyle="-.", linewidth=1.5,
                  label=rf"Khớp kỳ vọng $O(\log_2 n)$ ($\approx {c_h:.2f}\log_2 n$)")
    apply_n_ticks(ax_h, sizes, log_x=True)
    ax_h.set_xlabel("Kích thước đầu vào $n$ (số khóa, thang log)")
    ax_h.set_ylabel("Chiều cao trung bình $h$ (± độ lệch chuẩn)")
    ax_h.set_title("Chiều cao cây Treap theo $n$")
    ax_h.legend(loc="best", frameon=True, framealpha=0.92)

    if len(s_rand["n"]) > 0:
        c_nlogn = fit_scale(s_rand["n"], s_rand["avg_t"], lambda x: x * np.log2(x))
        ax_t.plot(
            n_grid, c_nlogn * n_grid * np.log2(n_grid),
            color="#0B4F6C", linestyle=":", linewidth=1.7,
            label=rf"Khớp $O(n\log_2 n)$ ($c={format_coeff(c_nlogn)}$)",
        )
    s_asc = get_series(rows, "Treap", "Tang dan")
    if len(s_asc["n"]) > 0:
        c_nlogn_sorted = fit_scale(s_asc["n"], s_asc["avg_t"], lambda x: x * np.log2(x))
        ax_t.plot(
            n_grid, c_nlogn_sorted * n_grid * np.log2(n_grid),
            color="#660000", linestyle="-.", linewidth=1.4,
            label=rf"Khớp $O(n\log_2 n)$ tăng dần ($c={format_coeff(c_nlogn_sorted)}$)",
        )
    ax_t.set_yscale("log")
    apply_n_ticks(ax_t, sizes, log_x=True)
    ax_t.set_xlabel("Kích thước đầu vào $n$ (số khóa, thang log)")
    ax_t.set_ylabel("Thời gian chèn trung bình (ms, thang log)")
    ax_t.set_title("Thời gian chèn $n$ khóa vào Treap")
    ax_t.legend(loc="upper left", frameon=True, framealpha=0.92)

    fig.suptitle("Phân tích độ phức tạp thực nghiệm — Cây Treap (kèm đường lý thuyết)", y=0.98)
    fig.tight_layout(rect=[0, 0, 1, 0.93])
    save_fig(fig, out_dir, "03_treap_complexity")


def plot_compare_height_random(rows: List[dict], sizes: List[int], out_dir: Path) -> None:
    fig, ax = plt.subplots(figsize=(8.8, 5.4))
    n_grid = np.geomspace(min(sizes), max(sizes), 200)

    for tree in TREE_ORDER:
        s = get_series(rows, tree, "Ngau nhien")
        if len(s["n"]) == 0:
            continue
        st = TREE_STYLE[tree]
        ax.errorbar(
            s["n"], s["avg_h"], yerr=s["std_h"],
            color=st["color"], marker=st["marker"], linewidth=2.0,
            markersize=6, capsize=3.5, label=st["label"],
        )

    ax.plot(n_grid, np.log2(n_grid), color="#333333", linestyle=":", linewidth=1.7,
            label=r"Lý tưởng: $\log_2 n$")
    ax.plot(n_grid, 1.44 * np.log2(n_grid + 2.0) - 0.328, color="#6A3D9A", linestyle="-.",
            linewidth=1.5, label=r"Cận trên AVL: $1.44\log_2(n+2)-0.328$")

    apply_n_ticks(ax, sizes, log_x=True)
    ax.set_xlabel("Kích thước đầu vào $n$ (số khóa, thang log)")
    ax.set_ylabel("Chiều cao trung bình $h$ (± độ lệch chuẩn)")
    ax.set_title("So sánh chiều cao cây ở kịch bản Ngẫu nhiên (BST vs AVL vs Treap)")
    ax.legend(loc="upper left", frameon=True, framealpha=0.92)

    fig.tight_layout()
    save_fig(fig, out_dir, "04_compare_height_random")


def plot_compare_height_sorted(rows: List[dict], sizes: List[int], scenarios: List[str], out_dir: Path) -> None:
    sorted_scs = [sc for sc in ["Tang dan", "Giam dan"] if sc in scenarios]
    if not sorted_scs:
        return
    fig, axes = plt.subplots(1, len(sorted_scs), figsize=(6.6 * len(sorted_scs), 5.2), squeeze=False)
    n_grid = np.geomspace(min(sizes), max(sizes), 200)

    for ax, sc in zip(axes[0], sorted_scs):
        for tree in TREE_ORDER:
            s = get_series(rows, tree, sc)
            if len(s["n"]) == 0:
                continue
            st = TREE_STYLE[tree]
            ax.errorbar(
                s["n"], s["avg_h"], yerr=s["std_h"],
                color=st["color"], marker=st["marker"], linewidth=2.0,
                markersize=6, capsize=3, label=st["label"],
            )
        ax.plot(n_grid, np.log2(n_grid), color="#333333", linestyle=":", linewidth=1.6,
                label=r"Tham chiếu: $\log_2 n$")
        ax.plot(n_grid, n_grid - 1.0, color="#8C1515", linestyle="-.", linewidth=1.2, alpha=0.65,
                label=r"Suy biến tuyến tính: $n - 1$")
        ax.set_yscale("log")
        apply_n_ticks(ax, sizes, log_x=True)
        ax.set_xlabel("Kích thước đầu vào $n$ (số khóa, thang log)")
        ax.set_ylabel("Chiều cao trung bình $h$ (thang log)")
        ax.set_title(f"Kịch bản {SCENARIO_LABELS.get(sc, sc)}")
        ax.legend(loc="best", frameon=True, framealpha=0.92)

    fig.suptitle("So sánh chiều cao cây khi dữ liệu đã sắp xếp (thang logarit)", y=0.98)
    fig.tight_layout(rect=[0, 0, 1, 0.93])
    save_fig(fig, out_dir, "05_compare_height_sorted_log")


def plot_compare_height_ratio(rows: List[dict], sizes: List[int], scenarios: List[str], out_dir: Path) -> None:
    fig, (ax_r, ax_s) = plt.subplots(1, 2, figsize=(13.2, 5.2))

    # Ngau nhien (thang tuyen tinh)
    if "Ngau nhien" in scenarios:
        for tree in TREE_ORDER:
            s = get_series(rows, tree, "Ngau nhien")
            if len(s["n"]) == 0:
                continue
            st = TREE_STYLE[tree]
            ax_r.plot(
                s["n"], s["ratio"],
                color=st["color"], marker=st["marker"], linewidth=2.0,
                markersize=6, label=st["label"],
            )
    ax_r.axhline(1.0, color="#333333", linestyle=":", linewidth=1.5, label=r"Lý tưởng: $h/\log_2 n = 1$")
    ax_r.axhline(1.44, color="#6A3D9A", linestyle="-.", linewidth=1.4, label=r"Cận trên tiệm cận AVL: $1.44$")
    apply_n_ticks(ax_r, sizes, log_x=True)
    ax_r.set_xlabel("Kích thước đầu vào $n$ (số khóa, thang log)")
    ax_r.set_ylabel(r"Tỉ số $h / \log_2 n$")
    ax_r.set_title(r"Tỉ số $h / \log_2 n$ — Kịch bản Ngẫu nhiên")
    ax_r.legend(loc="best", frameon=True, framealpha=0.92)

    # Da sap xep (thang log)
    sorted_scs = [sc for sc in ["Tang dan", "Giam dan"] if sc in scenarios]
    for sc in sorted_scs:
        ls = "-" if sc == "Tang dan" else "--"
        short = "Tăng dần" if sc == "Tang dan" else "Giảm dần"
        for tree in TREE_ORDER:
            s = get_series(rows, tree, sc)
            if len(s["n"]) == 0:
                continue
            st = TREE_STYLE[tree]
            ax_s.plot(
                s["n"], s["ratio"],
                color=st["color"], marker=st["marker"], linestyle=ls,
                linewidth=1.8, markersize=5.2, label=f"{st['label']} ({short})",
            )
    ax_s.axhline(1.0, color="#333333", linestyle=":", linewidth=1.4, label=r"$h/\log_2 n = 1$")
    ax_s.set_yscale("log")
    apply_n_ticks(ax_s, sizes, log_x=True)
    y_min, y_max = ax_s.get_ylim()
    ax_s.set_ylim(y_min, y_max * 4.5)
    ax_s.set_xlabel("Kích thước đầu vào $n$ (số khóa, thang log)")
    ax_s.set_ylabel(r"Tỉ số $h / \log_2 n$ (thang log)")
    ax_s.set_title(r"Tỉ số $h / \log_2 n$ — Dữ liệu Tăng dần & Giảm dần")
    ax_s.legend(loc="upper left", frameon=True, framealpha=0.92, ncol=2)

    fig.suptitle(r"So sánh độ cân bằng qua tỉ số $h / \log_2 n$ (BST vs AVL vs Treap)", y=0.98)
    fig.tight_layout(rect=[0, 0, 1, 0.93])
    save_fig(fig, out_dir, "06_compare_height_ratio")


def plot_compare_time_all(rows: List[dict], sizes: List[int], scenarios: List[str], out_dir: Path) -> None:
    fig, axes = plt.subplots(2, 2, figsize=(13.4, 9.6))
    ax_rand, ax_asc = axes[0]
    ax_desc, ax_zoom = axes[1]

    def draw_panel(ax, sc: str, title: str, log_y: bool) -> None:
        if sc not in scenarios:
            ax.set_visible(False)
            return
        for tree in TREE_ORDER:
            s = get_series(rows, tree, sc)
            if len(s["n"]) == 0:
                continue
            st = TREE_STYLE[tree]
            ax.errorbar(
                s["n"], s["avg_t"], yerr=s["std_t"],
                color=st["color"], marker=st["marker"], linewidth=2.0,
                markersize=5.5, capsize=3, label=st["label"],
            )
        if log_y:
            ax.set_yscale("log")
        apply_n_ticks(ax, sizes, log_x=True)
        ax.set_xlabel("Kích thước đầu vào $n$ (số khóa, thang log)")
        ax.set_ylabel("Thời gian chèn TB (ms" + (", thang log)" if log_y else ")"))
        ax.set_title(title)
        ax.legend(loc="best", frameon=True, framealpha=0.92)

    draw_panel(ax_rand, "Ngau nhien", "Ngẫu nhiên (BST vs AVL vs Treap)", log_y=False)
    draw_panel(ax_asc, "Tang dan", "Tăng dần (thang log — BST suy biến $O(n^2)$)", log_y=True)
    draw_panel(ax_desc, "Giam dan", "Giảm dần (thang log — BST suy biến $O(n^2)$)", log_y=True)

    # Panel phong to AVL vs Treap o kich ban da sap xep (thang tuyen tinh)
    sorted_scs = [sc for sc in ["Tang dan", "Giam dan"] if sc in scenarios]
    for sc in sorted_scs:
        ls = "-" if sc == "Tang dan" else "--"
        short = "Tăng dần" if sc == "Tang dan" else "Giảm dần"
        for tree in ["AVL", "Treap"]:
            s = get_series(rows, tree, sc)
            if len(s["n"]) == 0:
                continue
            st = TREE_STYLE[tree]
            ax_zoom.errorbar(
                s["n"], s["avg_t"], yerr=s["std_t"],
                color=st["color"], marker=st["marker"], linestyle=ls,
                linewidth=1.9, markersize=5.2, capsize=3, label=f"{st['label']} ({short})",
            )
    apply_n_ticks(ax_zoom, sizes, log_x=False)
    ax_zoom.set_xlabel("Kích thước đầu vào $n$ (số khóa, thang tuyến tính)")
    ax_zoom.set_ylabel("Thời gian chèn TB (ms)")
    ax_zoom.set_title("Phóng to: AVL vs Treap trên dữ liệu đã sắp xếp")
    ax_zoom.legend(loc="upper left", frameon=True, framealpha=0.92)

    fig.suptitle("So sánh thời gian chèn $n$ khóa giữa BST, AVL và Treap trên 3 kịch bản", y=0.985)
    fig.tight_layout(rect=[0, 0, 1, 0.955])
    save_fig(fig, out_dir, "07_compare_time_all")


def main() -> int:
    script_dir = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description="Ve do thi do phuc tap BST / AVL / Treap tu file CSV.")
    parser.add_argument("--csv", type=Path, default=None, help="Duong dan file CSV ket qua benchmark.")
    parser.add_argument("--out", type=Path, default=script_dir, help="Thu muc luu anh PNG/PDF (mac dinh: charts/).")
    args = parser.parse_args()

    csv_path = args.csv.resolve() if args.csv else find_default_csv(script_dir)
    out_dir = args.out.resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    rows, sizes, scenarios = load_benchmark_csv(csv_path)
    print(f"=== VE BIEU DO DO PHUC TAP TU: {csv_path} ===")
    print(f"  So dong: {len(rows)} | {len(sizes)} moc n: {sizes} | Kich ban: {scenarios}")

    plot_bst(rows, sizes, scenarios, out_dir)
    plot_avl(rows, sizes, scenarios, out_dir)
    plot_treap(rows, sizes, scenarios, out_dir)
    plot_compare_height_random(rows, sizes, out_dir)
    plot_compare_height_sorted(rows, sizes, scenarios, out_dir)
    plot_compare_height_ratio(rows, sizes, scenarios, out_dir)
    plot_compare_time_all(rows, sizes, scenarios, out_dir)

    print(f"-> Hoan tat! Da xuat 7 cap bieu do (14 file PNG/PDF) vao: {out_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
