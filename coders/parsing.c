/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parsing.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: masbane <marvin@42.fr>                     +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/02 02:22:43 by masbane           #+#    #+#             */
/*   Updated: 2026/05/14 11:00:00 by masbane          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	validate_scheduler(t_config *config)
{
	if (strcmp(config->scheduler, "fifo")
		&& strcmp(config->scheduler, "edf"))
	{
		fprintf(stderr, "Error: scheduler must be 'fifo' or 'edf'\n");
		return (0);
	}
	return (1);
}

static int	validate_config_values(t_config *config)
{
	if (config->number_coder <= 0 || config->number_coder > MAX_CODERS)
	{
		fprintf(stderr, "Error: number_of_coders must be in 1..%d\n",
			MAX_CODERS);
		return (0);
	}
	if (config->time_to_burnout <= 0 || config->time_to_burnout > MAX_INT
		|| config->compiling_time <= 0 || config->compiling_time > MAX_INT
		|| config->debug_time <= 0 || config->debug_time > MAX_INT
		|| config->refactor_time <= 0 || config->refactor_time > MAX_INT
		|| config->compile_required <= 0 || config->compile_required > MAX_INT
		|| config->dongle_cooldown < 0 || config->dongle_cooldown > MAX_INT)
	{
		fprintf(stderr, "Error: invalid numeric configuration parameter\n");
		return (0);
	}
	return (1);
}

static void	assign_config_values(char **argv, t_config *config)
{
	config->number_coder = (int)ft_atol(argv[1]);
	config->time_to_burnout = ft_atol(argv[2]);
	config->compiling_time = ft_atol(argv[3]);
	config->debug_time = ft_atol(argv[4]);
	config->refactor_time = ft_atol(argv[5]);
	config->compile_required = (int)ft_atol(argv[6]);
	config->dongle_cooldown = ft_atol(argv[7]);
	config->scheduler = argv[8];
}

int	parse_argument(char **argv, t_config *config)
{
	assign_config_values(argv, config);
	if (!validate_scheduler(config))
		return (0);
	if (!validate_config_values(config))
		return (0);
	return (1);
}
