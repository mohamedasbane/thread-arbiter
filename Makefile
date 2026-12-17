all:
	@$(MAKE) -C coders all

test: all
	python3 tools/verify_and_viz.py --test

bench: all
	python3 tools/verify_and_viz.py --bench

viz: all
	python3 tools/verify_and_viz.py --viz

asan:
	cc -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -g \
		coders/main.c coders/dongle.c coders/monitor.c coders/parsing.c \
		coders/routine.c coders/scheduler.c coders/simulation.c coders/utils.c \
		-o coders/codexion_asan
	./coders/codexion_asan 5 800 80 80 80 3 25 edf > /dev/null
	./coders/codexion_asan 5 800 80 80 80 3 25 fifo > /dev/null
	rm -f coders/codexion_asan

tsan:
	cc -Wall -Wextra -Werror -pthread -fsanitize=thread -fPIE -pie -g \
		coders/main.c coders/dongle.c coders/monitor.c coders/parsing.c \
		coders/routine.c coders/scheduler.c coders/simulation.c coders/utils.c \
		-o coders/codexion_tsan
	./coders/codexion_tsan 5 800 100 100 100 3 25 edf > /dev/null
	./coders/codexion_tsan 5 800 100 100 100 3 25 fifo > /dev/null
	rm -f coders/codexion_tsan

clean:
	@$(MAKE) -C coders clean

fclean:
	@$(MAKE) -C coders fclean
	rm -f coders/codexion_tsan coders/codexion_asan

re: fclean all

.PHONY: all test bench viz asan tsan clean fclean re
