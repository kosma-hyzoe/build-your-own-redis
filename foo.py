import redis
cli = redis.Redis(decode_responses=True)
cli.set('a', 'hello')
foo = cli.get('a')
print(foo)


