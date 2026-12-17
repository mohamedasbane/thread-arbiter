/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: masbane <marvin@42.fr>                     +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/02 02:23:02 by masbane           #+#    #+#             */
/*   Updated: 2026/05/14 11:00:00 by masbane          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	ft_atol(const char *str)
{
	int		i;
	long	res;

	if (!str)
		return (-1);
	i = 0;
	res = 0;
	while ((str[i] >= 9 && str[i] <= 13) || str[i] == ' ')
		i++;
	if (str[i] == '+')
		i++;
	if (!str[i])
		return (-1);
	while (str[i])
	{
		if (str[i] < '0' || str[i] > '9')
			return (-1);
		res = res * 10 + (str[i] - '0');
		if (res > MAX_INT)
			return (-1);
		i++;
	}
	return (res);
}

long	get_current_time(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return (tv.tv_sec * 1000L + tv.tv_usec / 1000L);
}

void	smart_sleep(t_sim *sim, long duration_ms)
{
	long	end_time;
	long	remaining;

	end_time = get_current_time() + duration_ms;
	while (!simulation_stopped(sim))
	{
		remaining = end_time - get_current_time();
		if (remaining <= 0)
			break ;
		if (remaining > 5)
			usleep(1000);
		else
			usleep(250);
	}
}

void	safe_print(t_coder *coder, const char *msg)
{
	long	elapsed;

	pthread_mutex_lock(&coder->sim->state_mutex);
	if (!simulation_stopped(coder->sim))
	{
		elapsed = get_current_time() - coder->sim->start_time;
		printf("%ld %d %s\n", elapsed, coder->id + 1, msg);
		fflush(stdout);
	}
	pthread_mutex_unlock(&coder->sim->state_mutex);
}

void	print_burnout_and_stop(t_coder *coder)
{
	long	elapsed;

	pthread_mutex_lock(&coder->sim->state_mutex);
	if (!simulation_stopped(coder->sim))
	{
		stop_simulation(coder->sim);
		elapsed = get_current_time() - coder->sim->start_time;
		printf("%ld %d burned out\n", elapsed, coder->id + 1);
		fflush(stdout);
	}
	pthread_mutex_unlock(&coder->sim->state_mutex);
}
