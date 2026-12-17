/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: masbane <marvin@42.fr>                     +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/02 02:22:23 by masbane           #+#    #+#             */
/*   Updated: 2026/05/14 11:00:00 by masbane          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	init_coder_and_dongle(t_sim *sim, int i, long start)
{
	sim->coder[i]->id = i;
	sim->coder[i]->sim = sim;
	sim->coder[i]->last_compile_start = start;
	sim->coder[i]->burnout_deadline = start + sim->config->time_to_burnout;
	sim->coder[i]->compiles_done = 0;
	pthread_mutex_init(&sim->coder[i]->burnout_mutex, NULL);
	sim->coder[i]->left_dongle_id = i;
	sim->coder[i]->right_dongle_id = (i + 1) % sim->config->number_coder;
	sim->dongle[i]->id = i;
	sim->dongle[i]->available = 1;
	sim->dongle[i]->cooldown_until = 0;
	sim->dongle[i]->wait_count = 0;
	pthread_mutex_init(&sim->dongle[i]->mutex, NULL);
	pthread_cond_init(&sim->dongle[i]->cond, NULL);
}

static int	init_sim_objects(t_sim *sim, int i)
{
	sim->coder[i] = malloc(sizeof(t_coder));
	sim->dongle[i] = malloc(sizeof(t_dongle));
	if (!sim->coder[i] || !sim->dongle[i])
	{
		free(sim->coder[i]);
		free(sim->dongle[i]);
		free_sim_objects(sim, i);
		pthread_mutex_destroy(&sim->stop_mutex);
		pthread_mutex_destroy(&sim->state_mutex);
		return (0);
	}
	init_coder_and_dongle(sim, i, sim->start_time);
	return (1);
}

int	ft_simulation(t_sim *sim)
{
	int	i;

	i = 0;
	sim->stop_sim = 0;
	sim->start_time = get_current_time();
	pthread_mutex_init(&sim->stop_mutex, NULL);
	pthread_mutex_init(&sim->state_mutex, NULL);
	while (i < sim->config->number_coder)
	{
		if (!init_sim_objects(sim, i))
			return (0);
		i++;
	}
	return (1);
}

int	simulation_stopped(t_sim *sim)
{
	int	stopped;

	pthread_mutex_lock(&sim->stop_mutex);
	stopped = sim->stop_sim;
	pthread_mutex_unlock(&sim->stop_mutex);
	return (stopped);
}

void	stop_simulation(t_sim *sim)
{
	int	i;

	pthread_mutex_lock(&sim->stop_mutex);
	sim->stop_sim = 1;
	pthread_mutex_unlock(&sim->stop_mutex);
	i = 0;
	while (i < sim->config->number_coder)
	{
		pthread_mutex_lock(&sim->dongle[i]->mutex);
		pthread_cond_broadcast(&sim->dongle[i]->cond);
		pthread_mutex_unlock(&sim->dongle[i]->mutex);
		i++;
	}
}
