FROM ghcr.io/qqqqyyy/fastupsi@sha256:47610af00af65d354f8523305ab8bb61649d53bece2fcc7b989ce9c2f94da586
COPY vendor/volepsi.tar /tmp/volepsi.tar
COPY vendor/sparsehash.tar /tmp/sparsehash.tar
RUN mkdir -p /opt/align-volepsi /opt/align-sparsehash && tar -xf /tmp/volepsi.tar -C /opt/align-volepsi && tar -xf /tmp/sparsehash.tar -C /opt/align-sparsehash
RUN cmake -S /home/fastupsi/libOTe -B /home/fastupsi/libOTe/out/build/linux -DENABLE_CIRCUITS=ON && cmake --build /home/fastupsi/libOTe/out/build/linux --target libOTe -j 4
COPY scripts/adapt_dependencies.py /opt/adapt_dependencies.py
RUN python3 /opt/adapt_dependencies.py /opt/align-volepsi
COPY native/CMakeLists.txt /opt/align-native/CMakeLists.txt
RUN touch /opt/align-native/align.cpp
RUN cmake -S /opt/align-native -B /opt/align-build -DCMAKE_BUILD_TYPE=Release -DFETCH_AUTO=OFF -DlibOTe_DIR=/home/fastupsi/libOTe/out/build/linux -Dcoproto_DIR=/home/fastupsi/libOTe/out/build/linux/coproto/coproto -Dmacoro_DIR=/home/fastupsi/libOTe/out/build/linux/macoro/macoro '-DCMAKE_PREFIX_PATH=/home/fastupsi/libOTe/out/build/linux;/home/fastupsi/libOTe/out/install/linux' -DSPARSEHASH_INCLUDE_DIRS=/opt/align-sparsehash -DVOLE_PSI_ENABLE_BOOST=ON -DVOLE_PSI_ENABLE_GMW=ON -DVOLE_PSI_ENABLE_CPSI=OFF -DVOLE_PSI_ENABLE_OPPRF=ON -DVOLE_PSI_ENABLE_BITPOLYMUL=OFF && cmake --build /opt/align-build --target volePSI -j 4
COPY native/ /opt/align-native/
RUN cmake --build /opt/align-build --target align_native -j 4
COPY native /app/native
COPY alignbench /app/alignbench
COPY tests /app/tests
COPY scripts /app/scripts
WORKDIR /app
ENV PYTHONPATH=/app PYTHONUNBUFFERED=1 PYTHONDONTWRITEBYTECODE=1 ALIGN_BINARY=/opt/align-build/align_native
ENTRYPOINT ["python3"]
