/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: masbane <marvin@42.fr>                     +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/02 02:20:36 by masbane           #+#    #+#             */
/*   Updated: 2026/05/14 11:00:00 by masbane          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <stdio.h>
# include <unistd.h>
# include <stdlib.h>
# include <string.h>
# include <pthread.h>
# include <sys/time.h>

# define MAX_CODERS 15000
# define MAX_INT 2147483647
# define MAX_WAITING MAX_CODERS

typedef struct s_config
{
	int		number_coder;
	long	time_to_burnout;
	long	compiling_time;
	long	debug_time;
	long	refactor_time;
	int		compile_required;
	long	dongle_cooldown;
	char	*scheduler;
}	t_config;

typedef struct s_take_ctx
{
	long			now;
	struct timespec	ts;
}	t_take_ctx;

typedef struct s_sim	t_sim;

typedef struct s_dongle
{
	int				id;
	int				available;
	long			cooldown_until;
	pthread_mutex_t	mutex;
	pthread_cond_t	cond;
	int				waiting[MAX_WAITING];
	int				wait_count;
}	t_dongle;

typedef struct s_coder
{
	int				id;
	long			last_compile_start;
	pthread_mutex_t	burnout_mutex;
	long			burnout_deadline;
	int				compiles_done;
	int				left_dongle_id;
	int				right_dongle_id;
	pthread_t		thread;
	t_sim			*sim;
}	t_coder;

typedef struct s_sim
{
	t_config		*config;
	t_coder			*coder[MAX_CODERS];
	t_dongle		*dongle[MAX_CODERS];
	long			start_time;
	pthread_mutex_t	state_mutex;
	pthread_mutex_t	stop_mutex;
	int				stop_sim;
}	t_sim;

int		simulation_stopped(t_sim *sim);
void	stop_simulation(t_sim *sim);
void	*monitor_simulation(void *arg);
void	*coder_routine(void *arg);
int		parse_argument(char **argv, t_config *config);
int		ft_simulation(t_sim *sim);
void	add_to_scheduler(t_dongle *dongle, t_coder *coder);
void	remove_first_waiting(t_dongle *dongle);
void	remove_waiting_coder(t_dongle *dongle, int coder_id);
long	get_current_time(void);
void	smart_sleep(t_sim *sim, long duration_ms);
void	safe_print(t_coder *coder, const char *msg);
void	print_burnout_and_stop(t_coder *coder);
long	ft_atol(const char *str);
int		try_take_dongle(t_coder *coder, t_dongle *dongle);
void	release_dongle(t_dongle *dongle, long cooldown);
int		check_take_now(t_coder *coder, t_dongle *dongle, long now);
int		wait_cooldown_step(t_dongle *dongle, t_take_ctx *ctx);
void	free_sim_objects(t_sim *sim, int count);

#endif
