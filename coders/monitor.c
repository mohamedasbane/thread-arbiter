/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: masbane <marvin@42.fr>                     +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/02 02:22:04 by masbane           #+#    #+#             */
/*   Updated: 2026/05/14 11:00:00 by masbane          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	check_coder_finished(t_sim *sim, int i)
{
	int	done;

	pthread_mutex_lock(&sim->coder[i]->burnout_mutex);
	done = sim->coder[i]->compiles_done;
	pthread_mutex_unlock(&sim->coder[i]->burnout_mutex);
	if (done >= sim->config->compile_required)
		return (1);
	return (0);
}

static int	check_coder_burnout(t_sim *sim, int i)
{
	long	deadline;

	pthread_mutex_lock(&sim->coder[i]->burnout_mutex);
	deadline = sim->coder[i]->burnout_deadline;
	pthread_mutex_unlock(&sim->coder[i]->burnout_mutex);
	if (get_current_time() > deadline)
	{
		print_burnout_and_stop(sim->coder[i]);
		return (1);
	}
	return (0);
}

static int	monitor_coders(t_sim *sim)
{
	int	i;
	int	all_finished;

	all_finished = 1;
	i = 0;
	while (i < sim->config->number_coder)
	{
		if (check_coder_finished(sim, i))
		{
			i++;
			continue ;
		}
		all_finished = 0;
		if (check_coder_burnout(sim, i))
			return (1);
		i++;
	}
	if (all_finished)
	{
		stop_simulation(sim);
		return (1);
	}
	return (0);
}

void	*monitor_simulation(void *arg)
{
	t_sim	*sim;

	sim = (t_sim *)arg;
	while (!simulation_stopped(sim))
	{
		if (monitor_coders(sim))
			return (NULL);
		usleep(200);
	}
	return (NULL);
}

void	free_sim_objects(t_sim *sim, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		if (sim->coder[i])
		{
			pthread_mutex_destroy(&sim->coder[i]->burnout_mutex);
			free(sim->coder[i]);
		}
		if (sim->dongle[i])
		{
			pthread_mutex_destroy(&sim->dongle[i]->mutex);
			pthread_cond_destroy(&sim->dongle[i]->cond);
			free(sim->dongle[i]);
		}
		i++;
	}
}
