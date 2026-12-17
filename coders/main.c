/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: masbane <marvin@42.fr>                     +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/02 02:21:54 by masbane           #+#    #+#             */
/*   Updated: 2026/05/14 11:00:00 by masbane          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	create_threads(t_sim *sim, pthread_t *monitor, int count)
{
	int	i;

	if (pthread_create(monitor, NULL, monitor_simulation, sim) != 0)
		return (-1);
	i = 0;
	while (i < count)
	{
		if (pthread_create(&sim->coder[i]->thread,
				NULL, coder_routine, sim->coder[i]) != 0)
		{
			stop_simulation(sim);
			return (i);
		}
		i++;
	}
	return (count);
}

static void	join_threads(t_sim *sim, pthread_t monitor, int started)
{
	int	i;

	i = 0;
	while (i < started)
	{
		pthread_join(sim->coder[i]->thread, NULL);
		i++;
	}
	pthread_join(monitor, NULL);
}

static void	cleanup_simulation(t_sim *sim, int count)
{
	free_sim_objects(sim, count);
	pthread_mutex_destroy(&sim->stop_mutex);
	pthread_mutex_destroy(&sim->state_mutex);
}

static int	init_simulation(char **argv, t_config *config, t_sim *sim)
{
	if (!parse_argument(argv, config))
		return (0);
	sim->config = config;
	if (!ft_simulation(sim))
		return (0);
	return (1);
}

int	main(int ac, char **argv)
{
	t_config	config;
	pthread_t	monitor;
	t_sim		sim;
	int			started;

	if (ac != 9)
	{
		fprintf(stderr, "Usage: %s <num_coders> <burnout> <compile> <debug> "
			"<refactor> <compiles_req> <cooldown> <fifo|edf>\n", argv[0]);
		return (1);
	}
	if (!init_simulation(argv, &config, &sim))
		return (1);
	started = create_threads(&sim, &monitor, config.number_coder);
	if (started >= 0)
		join_threads(&sim, monitor, started);
	cleanup_simulation(&sim, config.number_coder);
	if (started != config.number_coder)
		return (1);
	return (0);
}
