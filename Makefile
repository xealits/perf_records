run_quom:
	quom include/perf_records/single_header.hpp -I include/ dist_header.hpp
	sed -i '27,$ { /^\/\/ SPDX-.*$/d }' dist_header.hpp

