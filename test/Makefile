NAME = tester


#----COLORS----#
RESET = \033[0m
WHITE_BOLD = \033[1;39m
BLACK = \033[1;30m
RED = \033[1;31m
RED_REGULAR = \033[0;31m
GREEN = \033[1;32m
YELLOW = \033[1;33m
BLUE = \033[1;34m
PINK = \033[1;35m
CYAN = \033[1;36m


#----COMPILER----#
CC = cc
CCFLAGS += -Wall -Wextra -Werror -Wpedantic -O2 \
		   -Dopendir=mock_opendir -Dreaddir=mock_readdir -Dclosedir=mock_closedir \
		   -Dstat=stat_mock -Dlstat=lstat_mock \
		   -Dlgetxattr=lgetxattr_mock \
		   -Dreadlink=readlink_mock \
		   -Dtime=time_mock -Dctime=ctime_mock \
		   -Disatty=isatty_mock \
		   -Dioctl=ioctl_mock \
		   -Dgetpwuid=getpwuid_mock -Dgetgrgid=getgrgid_mock \
		   -Dft_output_flush=output_flush_mock \
		   -Dft_printf=printf_mock -Dft_fprintf=fprintf_mock
COVERAGE_FLAGS = -fprofile-arcs -ftest-coverage

MOCK_CPPFLAGS = -U_FORTIFY_SOURCE


#----DIRS----#
BUILD_DIR = bin/
BIN_DIR = $(BUILD_DIR)$(TEST_MODE)/
UNIT_BIN = $(BIN_DIR)$(NAME)
E2E_BIN_DIR = $(abspath $(BIN_DIR)e2e)/
E2E_BIN = $(E2E_BIN_DIR)ft_ls
COVER_BIN_DIR = $(BUILD_DIR)coverage/
SRC = src/
INC = inc/
SUITES_DIR = $(SRC)/suites
MOCKS_DIR = $(SRC)/mocks
REPORTS_DIR = reports/


#----TESTING----#
TEST_MODE ?= fsanitize
TEST_FLAGS :=
TEST_RUNNER :=
RUN_PREREQUISITES :=

ifeq ($(TEST_MODE),fsanitize)
TEST_FLAGS := -g -fsanitize=address
else ifeq ($(TEST_MODE),valgrind)
TEST_FLAGS := -g
TEST_RUNNER := valgrind --quiet --vgdb=no --leak-check=full --error-exitcode=99
RUN_PREREQUISITES := check-valgrind
else ifneq ($(TEST_MODE),none)
$(error Invalid TEST_MODE '$(TEST_MODE)'. Expected fsanitize, valgrind or none)
endif

REPORT_OUTPUT_MODE ?= file


#----CUNIT----#
FRAMEWORKS_DIR = $(CURDIR)/frameworks
CUNIT_DIR = $(FRAMEWORKS_DIR)/CUnit
CUNIT_ROOT = $(CUNIT_DIR)/CUnit
CUNIT_BUILD_DIR = $(CUNIT_DIR)/build
CUNIT_LIB = $(CUNIT_BUILD_DIR)/libcunit.a


#----ROOT PROJ----#
ROOT_DIR = ..
ROOT_SRC = $(ROOT_DIR)/src
ROOT_INC = $(ROOT_DIR)/inc
LIBFT_DIR = $(ROOT_DIR)/libft
LIBFT_BUILD_DIR = $(abspath $(BIN_DIR)libft)
LIBFT_LIB = $(LIBFT_BUILD_DIR)/libft.a
E2E_LIBFT_LIB = $(E2E_BIN_DIR)libft/libft.a


#----INCLUDES----#
INCLUDES = -I$(INC) -I$(ROOT_INC) -I$(LIBFT_DIR) -I$(CUNIT_ROOT)
LDFLAGS = $(LIBFT_LIB)


#----VPATH----#
vpath %.c	$(SRC):\
			$(SUITES_DIR):\
			$(MOCKS_DIR):\
			$(ROOT_SRC)/application:\
			$(ROOT_SRC)/parsed_arguments:\
			$(ROOT_SRC)/parsed_arguments/options:\
			$(ROOT_SRC)/parsed_arguments/file_operands:\
			$(ROOT_SRC)/filesystem:\
			$(ROOT_SRC)/utils:\
			$(ROOT_SRC)/file_entry:\
			$(ROOT_SRC)/scanner:\
			$(ROOT_SRC)/renderer:\
			$(ROOT_SRC)/renderer/strategies:\
			$(ROOT_SRC)/sorter:\
			$(ROOT_SRC)/path_builder:\
			$(ROOT_SRC)/error_reporter:\
			$(ROOT_SRC)/result



#----SHARED----#
ROOT_SRCS = application.c \
			parsed_arguments.c \
			options.c \
			file_operands.c \
			terminal.c \
			directory.c \
			date.c \
			identity.c \
			file_acl.c \
			file_metadata.c \
			file_stats.c \
			file_entry.c \
			file_entry_array.c \
			scanner.c \
			renderer.c \
			render_colors.c \
			single_column_strategy.c \
			multi_column_strategy.c \
			long_format_strategy.c \
			sorter.c \
			path_builder.c \
			error_reporter.c \
			result.c

SRCS = main.c \
		vfs_mock.c \
		directory_mock.c \
		print_mock.c \
		stat_mock.c \
		lgetxattr_mock.c \
		readlink_mock.c \
		isatty_mock.c \
		ioctl_mock.c \
		identity_mock.c \
		date_suite.c \
		directory_suite.c \
		file_entry_suite.c \
		renderer_suite.c \
		scanner_suite.c \
		file_stats_suite.c \
		sorter_suite.c \
		path_builder_suite.c \
		parsed_arguments_suite.c \
		options_suite.c \
		file_operands_suite.c \
		application_suite.c \
		error_reporter_suite.c \
		result_suite.c \
		call_trace.c \
		$(ROOT_SRCS)

OBJS = $(SRCS:%.c=$(BIN_DIR)%.o)
DEPS = $(OBJS:%.o=%.d)



#----- R U L E S -----#

all: $(NAME)

$(NAME): $(UNIT_BIN)
	@ln -sfn $(UNIT_BIN) $@

$(UNIT_BIN): $(OBJS) $(CUNIT_LIB) $(LIBFT_LIB)
	@printf "$(BLUE)Linking objects and creating tester...$(RESET)\n"
	@$(CC) $(CCFLAGS) $(TEST_FLAGS) $(OBJS) $(CUNIT_LIB) $(LDFLAGS) -lm -o $@
	@echo "$(GREEN)[✓] $(PINK)$(NAME)$(GREEN) created$(RESET)"

$(BIN_DIR)%.o: %.c Makefile | $(CUNIT_LIB)
	@printf "$(CYAN)Compiling test: $(PINK)$(notdir $<)...$(RESET)\n"
	@mkdir -p $(BIN_DIR)
	@$(CC) $(CCFLAGS) $(TEST_FLAGS) $(MOCK_CPPFLAGS) $(INCLUDES) -MMD -c $< -o $@

$(LIBFT_LIB) $(E2E_LIBFT_LIB): force-libft
	@$(MAKE) --no-print-directory -C $(LIBFT_DIR) bonus NAME="$@" BINDIR="$(@D)" TEST_FLAGS="$(TEST_FLAGS)"

force-libft:

$(CUNIT_LIB): $(CUNIT_ROOT)/CMakeLists.txt
	@printf "$(CYAN)Configuring CUnit with CMake...$(RESET)\n"
	@cmake -S $(CUNIT_ROOT) -Wno-dev -B $(CUNIT_BUILD_DIR) -DCUNIT_DISABLE_TESTS=ON -DCUNIT_DISABLE_EXAMPLES=ON -DCUNIT_CMAKE_INSTALL=no 2>&1 >/dev/null
	@printf "$(CYAN)Building CUnit library...$(RESET)\n"
	@cmake --build $(CUNIT_BUILD_DIR) --target cunit --parallel >/dev/null

$(CUNIT_ROOT)/CMakeLists.txt: | setup-cunit

setup-cunit:
	@if [ ! -d "$(FRAMEWORKS_DIR)/CUnit" ]; then \
		git clone --depth 1 https://gitlab.com/cunity/cunit.git $(FRAMEWORKS_DIR)/CUnit >/dev/null || exit 1; \
	fi

clean:
	@rm -rf $(BUILD_DIR) $(CUNIT_BUILD_DIR)
	@rm -f $(NAME)
	@echo "$(RED)Test binaries deleted$(RESET)\n"

fclean: clean
	@rm -rf $(CUNIT_DIR) $(REPORTS_DIR)
	@echo "$(RED)Tester deleted$(RESET)\n"

re: fclean all

cover:
	@mkdir -p $(REPORTS_DIR)
	@$(MAKE) --no-print-directory TEST_MODE=none BIN_DIR="$(COVER_BIN_DIR)" CCFLAGS="$(CCFLAGS) $(COVERAGE_FLAGS)" "$(COVER_BIN_DIR)$(NAME)"
	@echo "$(CYAN)Generating $(WHITE_BOLD)coverage reports$(CYAN)...$(RESET)\n"
	@./$(COVER_BIN_DIR)$(NAME) > /dev/null
	@$(MAKE) --no-print-directory BIN_DIR="$(COVER_BIN_DIR)" gcov_report REPORT_OUTPUT_MODE="$(REPORT_OUTPUT_MODE)"
	@rm -rf $(COVER_BIN_DIR)

gcov_report:
	@mkdir -p $(REPORTS_DIR)
	@gcov -b -o $(BIN_DIR) $(ROOT_SRCS) > /dev/null 2>&1
	@mv -f *.gcov $(REPORTS_DIR) >/dev/null 2>&1 || true
	@./generate_coverage_reports.sh "$(REPORT_OUTPUT_MODE)"
	@echo "$(GREEN)[✓] $(PINK)Coverage reports saved in $(REPORTS_DIR)$(GREEN)$(RESET)"

check-valgrind:
	@command -v valgrind >/dev/null || { echo "valgrind is required for TEST_MODE=valgrind" >&2; exit 1; }

run: $(RUN_PREREQUISITES) all
	@echo "$(CYAN)Running $(WHITE_BOLD)tests$(CYAN)...$(RESET)\n"
	@$(TEST_RUNNER) ./$(UNIT_BIN)

e2e: $(RUN_PREREQUISITES) $(E2E_LIBFT_LIB)
	@$(MAKE) --no-print-directory -C $(ROOT_DIR) "$(E2E_BIN)" NAME="$(E2E_BIN)" BIN_DIR="$(E2E_BIN_DIR)" LIBFT_LIB="$(E2E_LIBFT_LIB)" TEST_FLAGS="$(TEST_FLAGS)"
	@echo "$(CYAN)Running $(WHITE_BOLD)E2E tests$(CYAN)...$(RESET)\n"
	@rm -rf ./testdir
	@mkdir -p ./testdir
	@(cd ./testdir && nc -lkU my_socket.sock > /dev/null) & socket_pid=$$!; \
	   FT_LS_BIN="$(E2E_BIN)" TEST_RUNNER="$(TEST_RUNNER)" ./run_e2e.sh; \
	   e2e_status=$$?; \
	   kill $$socket_pid 2>/dev/null || true; \
	   rm -f ./testdir/my_socket.sock; \
	   exit $$e2e_status

.PHONY: all \
	$(NAME) \
	force-libft \
	check-valgrind \
	clean \
	fclean \
	re \
	run \
	e2e \
	cover \
	gcov_report \
	setup-cunit

-include $(DEPS)

.SILENT:
