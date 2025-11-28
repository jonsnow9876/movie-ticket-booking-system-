<template>
  <div class="container">
    <h1>🎬 Cinema Ticket Booking System</h1>

    <!-- AVAILABLE MOVIES -->
    <section>
      <h2>Available Movies</h2>

      <div v-if="loading">Loading movies...</div>

      <ul v-else>
        <li v-for="movie in movies" :key="movie.id">
          🎥 {{ movie.title }} — {{ movie.genre }}
          (Seats: {{ movie.seats }}, ₹{{ movie.price }})
        </li>
      </ul>
    </section>

    <hr />

    <!-- BOOKING FORM -->
    <section>
      <h2>Book a Ticket</h2>

      <form @submit.prevent="bookMovie">
        <label>Movie ID:</label>
        <input v-model.number="form.movie_id" type="number" required />

        <label>Name:</label>
        <input v-model="form.name" type="text" required />

        <label>Email:</label>
        <input v-model="form.email" type="email" required />

        <label>Seats:</label>
        <input v-model.number="form.seats" type="number" min="1" required />

        <button type="submit" :disabled="booking">Book Now</button>
      </form>

      <p v-if="message" :class="['message', messageType]">{{ message }}</p>
    </section>
  </div>
</template>

<script setup>
import { ref, onMounted } from "vue";
import axios from "axios";

const movies = ref([]);
const loading = ref(true);
const booking = ref(false);
const message = ref("");
const messageType = ref("success");

// Form model
const form = ref({
  movie_id: "",
  name: "",
  email: "",
  seats: 1,
});

// Fetch movies from backend
const fetchMovies = async () => {
  loading.value = true;

  try {
    const res = await axios.get("http://localhost:8080/movies");
    movies.value = Object.values(res.data);
  } catch (err) {
    console.error("Could not load movies", err);
    message.value = "❌ Could not load movies.";
    messageType.value = "error";
  }

  loading.value = false;
};

// Book a movie
const bookMovie = async () => {
  booking.value = true;
  message.value = "";

  try {
    const res = await axios.post("http://localhost:8080/book", form.value);

    if (res.status === 200) {
      message.value = "🎉 Booking confirmed successfully!";
      messageType.value = "success";

      // Reset form
      form.value = { movie_id: "", name: "", email: "", seats: 1 };

      await fetchMovies(); // refresh seats
      booking.value = false;
      return;
    }
  } catch (err) {
    console.error("Booking error:", err);

    if (err.response) {
      message.value = "❌ " + err.response.data.message;
    } else {
      message.value = "❌ Booking failed. Check server.";
    }

    messageType.value = "error";
  }

  booking.value = false;
};

onMounted(fetchMovies);
</script>

<style>
body {
  font-family: "Segoe UI", sans-serif;
  background: #f9fafb;
  margin: 0;
  display: flex;
  justify-content: center;
}

.container {
  width: 600px;
  margin-top: 40px;
  background: white;
  padding: 25px 40px;
  border-radius: 12px;
  box-shadow: 0 4px 16px rgba(0, 0, 0, 0.1);
}

h1 {
  color: #0a58ca;
  text-align: center;
}

hr {
  margin: 25px 0;
}

label {
  margin-top: 10px;
}

input {
  padding: 10px;
  border-radius: 6px;
  border: 1px solid #ddd;
}

button {
  margin-top: 15px;
  background-color: #0a58ca;
  color: white;
  padding: 12px;
  border: none;
  border-radius: 6px;
  cursor: pointer;
}

button:disabled {
  opacity: 0.6;
  cursor: not-allowed;
}

.message {
  margin-top: 15px;
  padding: 10px;
  border-radius: 6px;
}

.message.success {
  background: #e7f3ff;
  border: 1px solid #b6dfff;
  color: #004085;
}

.message.error {
  background: #ffe5e5;
  border: 1px solid #ffb6b6;
  color: #900;
}
</style>
