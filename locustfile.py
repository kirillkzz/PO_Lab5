from locust import HttpUser, task, between

class FastStaticWebUser(HttpUser):
    wait_time = between(0.1, 0.5)

    @task(3)
    def load_index(self):
        self.client.get("/")

    @task(2)
    def load_page2(self):
        self.client.get("/page2.html")