/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: masbane <marvin@42.fr>                     +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/02 02:22:52 by masbane           #+#    #+#             */
/*   Updated: 2026/05/14 11:00:00 by masbane          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static long	read_deadline(t_coder *coder)
{
	long	deadline;

	pthread_mutex_lock(&coder->burnout_mutex);
	deadline = coder->burnout_deadline;
	pthread_mutex_unlock(&coder->burnout_mutex);
	return (deadline);
}

static void	add_edf(t_dongle *dongle, t_coder *coder, t_sim *sim)
{
	int		i;
	long	coder_deadline;
	long	queued_deadline;

	i = dongle->wait_count - 1;
	coder_deadline = read_deadline(coder);
	while (i >= 0)
	{
		queued_deadline = read_deadline(sim->coder[dongle->waiting[i]]);
		if (queued_deadline <= coder_deadline)
			break ;
		dongle->waiting[i + 1] = dongle->waiting[i];
		i--;
	}
	dongle->waiting[i + 1] = coder->id;
	dongle->wait_count++;
}

void	add_to_scheduler(t_dongle *dongle, t_coder *coder)
{
	if (dongle->wait_count >= MAX_WAITING)
		return ;
	if (!strcmp(coder->sim->config->scheduler, "fifo"))
	{
		dongle->waiting[dongle->wait_count] = coder->id;
		dongle->wait_count++;
	}
	else
		add_edf(dongle, coder, coder->sim);
}

void	remove_first_waiting(t_dongle *dongle)
{
	int	i;

	if (dongle->wait_count <= 0)
		return ;
	i = 1;
	while (i < dongle->wait_count)
	{
		dongle->waiting[i - 1] = dongle->waiting[i];
		i++;
	}
	dongle->wait_count--;
}

void	remove_waiting_coder(t_dongle *dongle, int coder_id)
{
	int	i;

	i = 0;
	while (i < dongle->wait_count)
	{
		if (dongle->waiting[i] == coder_id)
		{
			while (i + 1 < dongle->wait_count)
			{
				dongle->waiting[i] = dongle->waiting[i + 1];
				i++;
			}
			dongle->wait_count--;
			return ;
		}
		i++;
	}
}
