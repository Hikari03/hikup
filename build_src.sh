cmake -B build -S . -DHIKUP_BUILD_SERVER=OFF && \
cmake --build build --target hikup -j $(nproc)
