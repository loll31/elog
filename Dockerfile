FROM gcc:latest
RUN apt-get -qq update && apt-get -y -qq install cmake && apt-get -y -qq install emacs
RUN git clone --quiet --recursive https://gitea.psi.ch/ritt/elog.git
WORKDIR /elog
RUN mkdir build && cd build && cmake .. && make
RUN ls -l build
