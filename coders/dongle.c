/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: masbane <marvin@42.fr>                     +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/14 10:42:59 by masbane           #+#    #+#             */
/*   Updated: 2026/05/14 11:00:00 by masbane          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	check_take_now(t_coder *coder, t_dongle *dongle, long now)
{
	(void)coder;
	if (dongle->available
		&& dongle->wait_count == 0
		&& now >= dongle->cooldown_until)
	{
		dongle->available = 0;
		pthread_mutex_unlock(&dongle->mutex);
		return (1);
	}
	return (0);
}

int	wait_cooldown_step(t_dongle *dongle, t_take_ctx *ctx)
{
	ctx->ts.tv_sec = dongle->cooldown_until / 1000L;
	ctx->ts.tv_nsec = (dongle->cooldown_until % 1000L) * 1000000L;
	pthread_cond_timedwait(&dongle->cond, &dongle->mutex, &ctx->ts);
	return (1);
}

static int	wait_turn_and_cooldown(t_coder *coder, t_dongle *dongle)
{
	t_take_ctx	ctx;

	while (!simulation_stopped(coder->sim))
	{
		ctx.now = get_current_time();
		if (dongle->available
			&& dongle->wait_count > 0
			&& dongle->waiting[0] == coder->id)
		{
			if (ctx.now >= dongle->cooldown_until)
			{
				dongle->available = 0;
				remove_first_waiting(dongle);
				return (1);
			}
			wait_cooldown_step(dongle, &ctx);
		}
		else
			pthread_cond_wait(&dongle->cond, &dongle->mutex);
	}
	remove_waiting_coder(dongle, coder->id);
	return (0);
}

int	try_take_dongle(t_coder *coder, t_dongle *dongle)
{
	long	now;

	pthread_mutex_lock(&dongle->mutex);
	if (simulation_stopped(coder->sim))
	{
		pthread_mutex_unlock(&dongle->mutex);
		return (0);
	}
	now = get_current_time();
	if (check_take_now(coder, dongle, now))
		return (1);
	add_to_scheduler(dongle, coder);
	if (!wait_turn_and_cooldown(coder, dongle))
	{
		pthread_mutex_unlock(&dongle->mutex);
		return (0);
	}
	pthread_mutex_unlock(&dongle->mutex);
	return (1);
}

void	release_dongle(t_dongle *dongle, long cooldown)
{
	pthread_mutex_lock(&dongle->mutex);
	dongle->available = 1;
	dongle->cooldown_until = get_current_time() + cooldown;
	pthread_cond_broadcast(&dongle->cond);
	pthread_mutex_unlock(&dongle->mutex);
}
