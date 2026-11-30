cmake -B build -S . -DHIKUP_STATIC=ON -DHIKUP_BUILD_SERVER=OFF && \
cmake --build build --target hikup -j $(nproc)
