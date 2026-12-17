/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   routine.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: masbane <marvin@42.fr>                     +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/02 02:22:14 by masbane           #+#    #+#             */
/*   Updated: 2026/05/14 11:00:00 by masbane          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	assign_dongles(t_coder *coder, int *first, int *second)
{
	if (coder->id % 2 == 0)
	{
		*first = coder->left_dongle_id;
		*second = coder->right_dongle_id;
	}
	else
	{
		*first = coder->right_dongle_id;
		*second = coder->left_dongle_id;
	}
}

static int	take_dongles(t_coder *coder, int first, int second)
{
	if (!try_take_dongle(coder, coder->sim->dongle[first]))
		return (0);
	safe_print(coder, "has taken a dongle");
	if (first == second)
	{
		while (!simulation_stopped(coder->sim))
			usleep(500);
		release_dongle(coder->sim->dongle[first],
			coder->sim->config->dongle_cooldown);
		return (0);
	}
	if (!try_take_dongle(coder, coder->sim->dongle[second]))
	{
		release_dongle(coder->sim->dongle[first],
			coder->sim->config->dongle_cooldown);
		return (0);
	}
	safe_print(coder, "has taken a dongle");
	return (1);
}

static void	mark_compile_start(t_coder *coder)
{
	long	now;

	now = get_current_time();
	pthread_mutex_lock(&coder->burnout_mutex);
	coder->last_compile_start = now;
	coder->burnout_deadline = now + coder->sim->config->time_to_burnout;
	pthread_mutex_unlock(&coder->burnout_mutex);
}

static int	compile_cycle(t_coder *coder, int first, int second)
{
	if (simulation_stopped(coder->sim))
	{
		release_dongle(coder->sim->dongle[first], 0);
		release_dongle(coder->sim->dongle[second], 0);
		return (0);
	}
	mark_compile_start(coder);
	safe_print(coder, "is compiling");
	smart_sleep(coder->sim, coder->sim->config->compiling_time);
	pthread_mutex_lock(&coder->burnout_mutex);
	coder->compiles_done++;
	pthread_mutex_unlock(&coder->burnout_mutex);
	release_dongle(coder->sim->dongle[first],
		coder->sim->config->dongle_cooldown);
	release_dongle(coder->sim->dongle[second],
		coder->sim->config->dongle_cooldown);
	return (!simulation_stopped(coder->sim));
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;
	int		first;
	int		second;

	coder = (t_coder *)arg;
	if (coder->id % 2 == 1)
		usleep(500);
	while (!simulation_stopped(coder->sim)
		&& coder->compiles_done < coder->sim->config->compile_required)
	{
		assign_dongles(coder, &first, &second);
		if (!take_dongles(coder, first, second))
			return (NULL);
		if (!compile_cycle(coder, first, second))
			return (NULL);
		if (coder->compiles_done >= coder->sim->config->compile_required)
			break ;
		safe_print(coder, "is debugging");
		smart_sleep(coder->sim, coder->sim->config->debug_time);
		if (simulation_stopped(coder->sim))
			return (NULL);
		safe_print(coder, "is refactoring");
		smart_sleep(coder->sim, coder->sim->config->refactor_time);
	}
	return (NULL);
}
