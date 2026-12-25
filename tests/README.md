# Bộ Test Chuẩn (`tests/`)

Thư mục này chứa bộ dữ liệu sinh sẵn (với `seed` cố định để tái tạo được), bộ test nhỏ có đáp án đã biết, và chương trình đo/xuất CSV để vẽ đồ thị vào `../charts/`.

## 1. Danh sách tệp
- `generate_tests.cpp` / `generate_tests.exe`: Script sinh 24 tệp dữ liệu theo 8 kích thước (`500`, `1000`, `2500`, `5000`, `10000`, `25000`, `50000`, `100000`) và 3 kịch bản (`Ngau nhien`, `Tang dan`, `Giam dan`) dùng `DataGenerator.h` với `BASE_SEED = 12345`.
- `manifest.csv`: Bảng kê tên tệp, kích thước `n`, kịch bản và `seed` tương ứng.
- `n*_ngau_nhien_seed*.txt`, `n*_tang_dan.txt`, `n*_giam_dan.txt`: Các tệp dữ liệu đầu vào (chỉ gồm các số nguyên cách nhau bởi khoảng trắng để nạp trực tiếp được bằng chức năng `1` trong `main.cpp`).
- `small_known.txt` & `small_known_expected.txt`: Bộ test nhỏ 7 phần tử (`10 20 30 40 50 25 5`) kèm đáp án chuẩn của `BST`, `AVL`, `Treap` (chiều cao, 4 phép duyệt và kết quả sau khi xóa nút `20`).
- `verify_tests.cpp` / `verify_tests.exe`: Chương trình kiểm thử tự động bộ test nhỏ có đáp án, các ca biên (cây rỗng, 1 nút, 4 phép xoay AVL `LL/RR/LR/RL`, Treap cố định priority) và kiểm tra toàn vẹn toàn bộ 24 tệp dữ liệu trong `manifest.csv`.
- `run_tests_benchmark.cpp` / `run_tests_benchmark.exe`: Đọc trực tiếp các tệp trong `tests/`, chạy đo hiệu năng 3 loại cây (`BST`, `AVL`, `Treap`) qua 3 kịch bản (`Ngau nhien`, `Tang dan`, `Giam dan`) với đủ 5 lần/mốc và xuất ra `tests_benchmark_results.csv` để vẽ biểu đồ.

## 2. Cách chạy nhanh trong Terminal (chạy được từ cả `d:\BAITAPLON` hoặc `d:\BAITAPLON\tests`)
1. **Tái tạo lại toàn bộ 24 tệp test từ seed cố định:**
   ```powershell
   .\tests\generate_tests.exe
   ```
2. **Chạy kiểm thử đúng đắn (small test có đáp án + ca biên + toàn bộ 24 tệp):**
   ```powershell
   .\tests\verify_tests.exe
   ```
3. **Chạy benchmark từ các tệp `tests/` để xuất CSV vẽ biểu đồ (`tests_benchmark_results.csv`):**
   ```powershell
   .\tests\run_tests_benchmark.exe
   ```
   *(Có thể chạy thử nhanh tới `n = 10000` trước bằng `.\tests\run_tests_benchmark.exe --max-n 10000 --runs 3`.)*

