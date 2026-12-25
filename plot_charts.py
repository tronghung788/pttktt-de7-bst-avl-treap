import os
import sys
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt


def detect_columns(df: pd.DataFrame):
    cols_lower = {c.lower().strip(): c for c in df.columns}

    def pick(candidates):
        for cand in candidates:
            if cand.lower() in cols_lower:
                return cols_lower[cand.lower()]
        return None

    col_n = pick(["n", "size", "num_keys", "count"])
    col_scenario = pick(["kichban", "scenario", "order", "case", "type", "data_type"])
    col_tree = pick(["loaicay", "tree", "algorithm", "algo", "structure"])
    col_time = pick(["thoigian_tb_ms", "time_ms", "avg_time_ms", "insert_ms", "elapsed_ms", "t_ms", "time"])
    col_height = pick(["chieucao_tb", "height_mean", "avg_height", "height", "h_mean", "h"])
    col_ratio = pick(["h_div_log2n", "ratio_h_log2n"])

    missing = [
        name for name, val in [
            ("n", col_n),
            ("KichBan", col_scenario),
            ("LoaiCay", col_tree),
            ("ThoiGian_TB_ms", col_time),
        ] if val is None
    ]
    if missing:
        raise ValueError(
            f"Khong tim thay cot bat buoc trong CSV: {missing}. "
            f"Cac cot hien co: {list(df.columns)}"
        )
    return col_n, col_scenario, col_tree, col_time, col_height, col_ratio


def theoretical_curve(tree_name: str, scenario: str, n_vals: np.ndarray, emp_vals: np.ndarray):
    name = tree_name.strip().lower()
    scen = scenario.strip().lower()

    if "bst" in name:
        if any(k in scen for k in ["tang", "giam", "sorted", "asc", "desc", "worst"]):
            base = n_vals.astype(float) ** 2
            label = "Ly thuyet O(n^2) (da scale)"
        else:
            base = n_vals.astype(float) * np.log2(np.maximum(n_vals, 2))
            label = "Ly thuyet O(n log n) (da scale)"
    else:
        base = n_vals.astype(float) * np.log2(np.maximum(n_vals, 2))
        label = "Ly thuyet O(n log n) (da scale)"

    denom = np.dot(base, base)
    scale = (np.dot(base, emp_vals) / denom) if denom > 0 else 1.0
    return base * scale, label


def should_use_log_scale(values: np.ndarray) -> bool:
    pos = values[values > 0]
    if pos.size < 2:
        return False
    return (pos.max() / pos.min()) > 25.0


def main():
    csv_path = sys.argv[1] if len(sys.argv) > 1 else "benchmark_results.csv"
    out_dir = sys.argv[2] if len(sys.argv) > 2 else "charts"

    if not os.path.exists(csv_path):
        print(f"[LOI] Khong tim thay file: {csv_path}")
        sys.exit(1)

    os.makedirs(out_dir, exist_ok=True)
    df = pd.read_csv(csv_path)
    col_n, col_scenario, col_tree, col_time, col_height, col_ratio = detect_columns(df)

    df[col_n] = pd.to_numeric(df[col_n], errors="coerce")
    df[col_time] = pd.to_numeric(df[col_time], errors="coerce")
    df = df.dropna(subset=[col_n, col_time]).sort_values(col_n)

    scenarios = df[col_scenario].astype(str).unique()
    trees = df[col_tree].astype(str).unique()

    # 1. Do thi rieng tung cay + duong ly thuyet (theo tung kich ban)
    for tree in trees:
        sub_tree = df[df[col_tree].astype(str) == tree]
        fig, ax = plt.subplots(figsize=(8.8, 5.4))
        all_t = []

        for scen in scenarios:
            g = sub_tree[sub_tree[col_scenario].astype(str) == scen].groupby(col_n, as_index=False)[col_time].mean()
            if g.empty:
                continue
            n_vals = g[col_n].to_numpy(dtype=float)
            t_vals = g[col_time].to_numpy(dtype=float)
            all_t.extend(t_vals.tolist())

            ax.plot(n_vals, t_vals, marker="o", linewidth=2, label=f"Thuc nghiem - {scen}")
            theo_vals, theo_lbl = theoretical_curve(tree, scen, n_vals, t_vals)
            ax.plot(n_vals, theo_vals, linestyle="--", linewidth=1.4, label=f"{theo_lbl} ({scen})")

        ax.set_title(f"Thoi gian thuc thi & duong ly thuyet - {tree}")
        ax.set_xlabel("Kich thuoc bo test n (so khoa)")
        ax.set_ylabel("Thoi gian trung binh (ms)")
        if all_t and should_use_log_scale(np.array(all_t, dtype=float)):
            ax.set_yscale("log")
        ax.grid(True, which="both", linestyle=":", alpha=0.6)
        ax.legend(fontsize=8.2)
        fig.tight_layout()

        safe_name = tree.strip().lower().replace(" ", "_")
        fig.savefig(os.path.join(out_dir, f"time_{safe_name}.png"), dpi=200)
        fig.savefig(os.path.join(out_dir, f"time_{safe_name}.pdf"))
        plt.close(fig)

    # 2. Do thi so sanh chung thoi gian theo tung kich ban
    for scen in scenarios:
        sub_scen = df[df[col_scenario].astype(str) == scen]
        fig, ax = plt.subplots(figsize=(8.8, 5.4))
        vals_all = []

        for tree in trees:
            g = sub_scen[sub_scen[col_tree].astype(str) == tree].groupby(col_n, as_index=False)[col_time].mean()
            if g.empty:
                continue
            n_vals = g[col_n].to_numpy(dtype=float)
            t_vals = g[col_time].to_numpy(dtype=float)
            vals_all.extend(t_vals.tolist())
            ax.plot(n_vals, t_vals, marker="o", linewidth=2, label=tree)

        ax.set_title(f"So sanh thoi gian thuc thi (BST / AVL / Treap) - {scen}")
        ax.set_xlabel("Kich thuoc bo test n (so khoa)")
        ax.set_ylabel("Thoi gian trung binh (ms)")
        if vals_all and should_use_log_scale(np.array(vals_all, dtype=float)):
            ax.set_yscale("log")
        ax.grid(True, which="both", linestyle=":", alpha=0.6)
        ax.legend()
        fig.tight_layout()

        safe_scen = scen.strip().lower().replace(" ", "_")
        fig.savefig(os.path.join(out_dir, f"compare_time_{safe_scen}.png"), dpi=200)
        fig.savefig(os.path.join(out_dir, f"compare_time_{safe_scen}.pdf"))
        plt.close(fig)

    # 3. Do thi so sanh chieu cao cay
    if col_height is not None:
        df[col_height] = pd.to_numeric(df[col_height], errors="coerce")
        for scen in scenarios:
            sub_scen = df[df[col_scenario].astype(str) == scen].dropna(subset=[col_height])
            if sub_scen.empty:
                continue
            fig, ax = plt.subplots(figsize=(8.8, 5.4))
            vals_h = []

            for tree in trees:
                g = sub_scen[sub_scen[col_tree].astype(str) == tree].groupby(col_n, as_index=False)[col_height].mean()
                if g.empty:
                    continue
                h_vals = g[col_height].to_numpy(dtype=float)
                vals_h.extend(h_vals.tolist())
                ax.plot(g[col_n], h_vals, marker="s", linewidth=2, label=tree)

            ax.set_title(f"So sanh chieu cao cay - {scen}")
            ax.set_xlabel("Kich thuoc bo test n (so khoa)")
            ax.set_ylabel("Chieu cao trung binh h (so canh)")
            if vals_h and should_use_log_scale(np.array(vals_h, dtype=float)):
                ax.set_yscale("log")
            ax.grid(True, which="both", linestyle=":", alpha=0.6)
            ax.legend()
            fig.tight_layout()

            safe_scen = scen.strip().lower().replace(" ", "_")
            fig.savefig(os.path.join(out_dir, f"compare_height_{safe_scen}.png"), dpi=200)
            fig.savefig(os.path.join(out_dir, f"compare_height_{safe_scen}.pdf"))
            plt.close(fig)

    print(f"[OK] Da xuat do thi vao thu muc: {out_dir}")


if __name__ == "__main__":
    main()