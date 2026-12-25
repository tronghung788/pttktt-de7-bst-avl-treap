# Đồ thị độ phức tạp (`charts/`)

Thư mục này chứa script Python (`plot_charts.py`) và toàn bộ 7 cặp biểu đồ (`PNG` 300 DPI + `PDF` vector) phục vụ **Mục 5.1.1** của báo cáo **Đề 7: Cây nhị phân tìm kiếm và cây cân bằng**.

## 1. Danh sách biểu đồ được xuất tự động
1. `01_bst_complexity.(png|pdf)` — Độ phức tạp riêng của **BST**: chiều cao (kèm $\log_2 n$ và $n - 1$) & thời gian chèn (khớp đường $c\cdot n\log_2 n$ và $c\cdot n^2$).
2. `02_avl_complexity.(png|pdf)` — Độ phức tạp riêng của **AVL**: chiều cao (kèm $\log_2 n$ và cận trên $1.44\log_2(n+2)-0.328$) & thời gian chèn (khớp đường $c\cdot n\log_2 n$).
3. `03_treap_complexity.(png|pdf)` — Độ phức tạp riêng của **Treap**: chiều cao TB ± độ lệch chuẩn (kèm $\log_2 n$ và đường khớp $O(\log_2 n)$) & thời gian chèn (khớp đường $c\cdot n\log_2 n$).
4. `04_compare_height_random.(png|pdf)` — So sánh chiều cao **BST vs AVL vs Treap** ở kịch bản **Ngẫu nhiên** (kèm $\log_2 n$ và cận trên AVL).
5. `05_compare_height_sorted_log.(png|pdf)` — So sánh chiều cao ở kịch bản **Tăng dần** và **Giảm dần** trên **trục Y logarit**.
6. `06_compare_height_ratio.(png|pdf)` — So sánh tỉ số $h / \log_2 n$ theo $n$ giữa 3 cấu trúc cây (phục vụ nhận xét ở Mục 5.1.2).
7. `07_compare_time_all.(png|pdf)` — So sánh thời gian chèn (ms) trên cả 3 kịch bản, kèm khung phóng to **AVL vs Treap** trên thang tuyến tính.

## 2. Yêu cầu môi trường
- Python 3 (đã cài sẵn `matplotlib` và `numpy`). Nếu chuyển sang máy khác:
  ```powershell
  python -m pip install matplotlib numpy
  ```

## 3. Cách chạy vẽ lại biểu đồ
Script tự ưu tiên đọc `tests/tests_benchmark_results.csv` (nếu chưa có sẽ tự chuyển sang `BaiTapLon/BaiTapLon/benchmark_results.csv`):

```powershell
# Chạy mặc định từ thư mục gốc D:\BAITAPLON
python .\charts\plot_charts.py

# Hoặc chỉ định file CSV cụ thể
python .\charts\plot_charts.py --csv .\BaiTapLon\BaiTapLon\benchmark_results.csv --out .\charts
```

*(Trong Antigravity IDE có thể chạy nhanh bằng `Ctrl + Shift + P` -> `Tasks: Run Task` -> **`Generate charts/ (Ve do thi PNG/PDF)`**).*

