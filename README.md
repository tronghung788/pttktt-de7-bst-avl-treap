# Đề 7: Cây nhị phân tìm kiếm và cây cân bằng (BST, AVL, Treap)

## 1. Thông tin môn học & nhóm thực hiện
- **Trường:** Đại học Mở TP. Hồ Chí Minh – Ngành Khoa học Máy tính CLC
- **Môn học:** Phân tích và Thiết kế Thuật toán
- **Giảng viên hướng dẫn:** Thầy Dương Thái Bảo
- **Nhóm 13:**
  - Huỳnh Kim Sơn – `2351010185`
  - Nguyễn Trọng Hùng – `2351010085`

## 2. Môi trường thực nghiệm tham chiếu
- **Hệ điều hành:** Microsoft Windows 11 Home Single Language (Build 26300, 64-bit)
- **CPU:** 12th Gen Intel(R) Core(TM) i5-12450H (8 nhân / 12 luồng)
- **RAM:** 24 GB (23.71 GB khả dụng)
- **Trình biên dịch C++:** WinLibs GCC (`g++ 16.2.0`, MinGW-W64 `x86_64-ucrt-posix-seh`, r3)
- **Chuẩn ngôn ngữ & cờ biên dịch:**
  - Chuẩn **C++20** (`-std=c++20`)
  - Bản đo benchmark (Release): `-O2 -static -Wall -Wextra`
  - Bản kiểm thử (Debug): `-g -O0`
- **Thư viện đo & sinh số ngẫu nhiên:** `std::chrono::steady_clock`, `std::mt19937_64`
- **Môi trường Python (vẽ đồ thị):** Python 3.14.0 (`matplotlib 3.11.2`, `numpy 2.5.5`)

```powershell
pip install pandas matplotlib numpy
```

## 3. Cấu trúc thư mục dự án (`BaiTapLon/`)

```text
BaiTapLon/
├── AVL.h                        # Cây tự cân bằng AVL (LL, RR, LR, RL)
├── BST.h                        # Cây nhị phân tìm kiếm chuẩn (duyệt/giải phóng lặp)
├── Treap.h                      # Cây Treap (BST theo key + Max-Heap theo priority)
├── ITree.h                      # Giao diện trừu tượng chung cho BST, AVL và Treap
├── DataGenerator.h              # Sinh khóa RandomPerm (Fisher-Yates), SortedAsc, SortedDesc
├── Validator.h                  # Kiểm tra checkInOrderStrict, isBST, isAVL, isHeap
├── Benchmark.h                  # Chạy ma trận thực nghiệm (warm-up + steady_clock) -> CSV
├── main.cpp                     # Menu CLI tương tác (chức năng 1..9, 0)
├── BaiTapLon_release.exe        # Tệp thực thi chính (bản Release)
├── benchmark_results.csv        # Số liệu thực nghiệm xuất từ chức năng 8 (menu chính)
├── plot_charts.py               # Script tái tạo hệ thống biểu đồ Chương 5 từ CSV
├── charts/                      # Đồ thị riêng từng cây + đồ thị so sánh (.png / .pdf)
├── tests/                       # Bộ dữ liệu kiểm thử & benchmark chuẩn (35 tệp)
│   ├── generate_tests.cpp/.exe      # Sinh 24 tệp dữ liệu (BASE_SEED = 12345) & manifest.csv
│   ├── verify_tests.cpp/.exe        # Kiểm thử tự động (test nhỏ, ca biên, xoay AVL, 24 tệp)
│   ├── run_tests_benchmark.cpp/.exe # Đo benchmark từ manifest.csv (5 lần lặp) -> CSV
│   ├── manifest.csv                 # Bảng kê 24 tệp dữ liệu (filename, n, scenario, seed)
│   ├── tests_benchmark_results.csv  # Số liệu chuẩn (72 dòng) dùng cho Chương 5
│   ├── small_known.txt              # Bộ test nhỏ 7 khóa: 10 20 30 40 50 25 5
│   ├── small_known_expected.txt     # Đáp án chuẩn BST, AVL, Treap (trước & sau remove(20))
│   ├── n{500..100000}_*.txt         # 24 tệp khóa đầu vào (8 mốc x 3 kịch bản)
│   └── README.md                    # Hướng dẫn riêng cho thư mục tests/
└── README.md
```

## 4. Cách biên dịch & chạy chương trình

### 4.1. Biên dịch bằng MinGW-W64 `g++`

```powershell
# Biên dịch và chạy chương trình chính (Release)
g++ -std=c++20 -O2 -static -Wall -Wextra main.cpp -o BaiTapLon_release.exe
.\BaiTapLon_release.exe

# Biên dịch bộ công cụ kiểm thử và benchmark trong tests/
g++ -std=c++20 -O2 -static tests/generate_tests.cpp -o tests/generate_tests.exe
g++ -std=c++20 -g -O0 tests/verify_tests.cpp -o tests/verify_tests.exe
g++ -std=c++20 -O2 -static tests/run_tests_benchmark.cpp -o tests/run_tests_benchmark.exe
``` 

### 4.2. Chức năng trong menu CLI (`main.cpp`)
- `1`: Import danh sách khóa từ tệp `.txt` (bỏ qua khóa trùng) & hiển thị cây.
- `2` / `3`: Tìm kiếm / xóa một khóa và kiểm tra lại bất biến.
- `4` / `5`: Xem hình dạng cây (nhánh trái/phải), số nút, chiều cao, tính hợp lệ và 4 phép duyệt (`Pre-order`, `In-order`, `Post-order`, `Level-order`).
- `6`: Test chịu tải `N = 100.000` khóa tăng dần trên cây hiện tại.
- `7`: Xóa toàn bộ cây (Reset).
- `8`: Chạy ma trận thực nghiệm tự động (`BST`, `AVL`, `Treap`, sinh 5 hoán vị độc lập mỗi mức `n`, có warm-up) và xuất `benchmark_results.csv`.
- `9`: Đổi loại cây đang thao tác (`1: BST`, `2: AVL`, `3: Treap`).
- `0`: Thoát.

## 5. Bộ test, kiểm tra tính đúng đắn & tái lập benchmark
- **Định dạng tệp `.txt`:** Danh sách khóa số nguyên phân biệt trong đoạn `[1, n]`, cách nhau bởi khoảng trắng (20 số/dòng, không có dòng header).
- **Kiểm thử tự động (12 nhóm ca kiểm thử `TC-01..TC-12`):**

```powershell
.\tests\verify_tests.exe
```

  Kiểm tra bộ `small_known.txt`, các ca biên (cây rỗng, 1 nút, khóa âm/0, `clear()` rồi chèn lại), 4 phép duyệt trước/sau `remove(20)`, 4 phép xoay AVL (`LL`, `RR`, `LR`, `RL`), Treap cố định `priority = 100`, và toàn vẹn 24 tệp trong `tests/manifest.csv`.
- **Chạy benchmark chuẩn trên 24 tệp `tests/`:**

```powershell
.\tests\run_tests_benchmark.exe
```

  Thực hiện 1 lượt warm-up + 5 lần lặp (`SoLanLap = 5`) bằng `std::chrono::steady_clock` riêng cho vòng lặp chèn. Treap đổi seed độc lập theo `treapSeed = 12345 + n * 100003 + r * 7919` (`r = 0..4`), kiểm tra bất biến qua `Validator` (`HopLe = TRUE`), và xuất `tests/tests_benchmark_results.csv` (72 dòng).
- **Tái tạo bộ dữ liệu test:** Chạy `.\tests\generate_tests.exe` với `BASE_SEED = 12345` (`seed = BASE_SEED + n` cho `Ngau nhien`, `seed = 0` cho `Tang dan` và `Giam dan`).

## 6. Vẽ lại đồ thị từ số liệu thô (`plot_charts.py` -> `charts/`)
Tại thư mục `BaiTapLon/`:

```powershell
python plot_charts.py
```

Script đọc các cột `n`, `log2n`, `KichBan`, `LoaiCay`, `SoLanLap`, `ChieuCao_TB`, `DoLechChuan_H`, `h_div_log2n`, `ThoiGian_TB_ms`, `DoLechChuan_T_ms`, `HopLe` để xuất 7 đồ thị (`.png` và `.pdf`) vào `charts/`:
- **Hình 5.1–5.3:** Phân tích chiều cao và thời gian chèn riêng cho `BST`, `AVL`, `Treap` kèm đường khớp lý thuyết.
- **Hình 5.4–5.6:** So sánh chiều cao ở kịch bản Ngẫu nhiên, Tăng dần/Giảm dần (thang log) và tỉ số chuẩn hóa `h / log2(n)`.
- **Hình 5.7:** So sánh thời gian chèn `n` khóa trên cả 3 kịch bản (kèm khung phóng to `AVL` vs `Treap`).

## 7. Đóng gói & nộp bài
- Báo cáo `PDF` (đã cập nhật Mục lục, Danh mục hình vẽ và Danh mục bảng).
- Mã nguồn C++ + `README.md`, thư mục `tests/` (kèm `manifest.csv`, `tests_benchmark_results.csv`), `benchmark_results.csv`, `plot_charts.py` + `charts/`.
- Slide thuyết trình (`PDF`/`PPTX`) và tệp `.txt` chứa liên kết nộp bài (repo đúng commit, báo cáo, slide, video demo có quyền xem cho giảng viên).
- Loại trừ các tệp build tạm hoặc tệp rác không cần thiết trước khi nén/chốt commit.