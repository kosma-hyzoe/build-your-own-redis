import redis
cli = redis.Redis()
cli.set('a', 'hello')
