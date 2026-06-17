import React, { useMemo, useState } from "react";
import {
  SafeAreaView,
  ScrollView,
  StatusBar,
  StyleSheet,
  Text,
  TextInput,
  TouchableOpacity,
  View,
} from "react-native";

export default function App() {
  const [reservationId, setReservationId] = useState("1");
  const [customerName, setCustomerName] = useState("Amina");
  const [result, setResult] = useState("Aucune action encore lancee.");

  const demoPayload = useMemo(
    () => ({
      action: "cancel_reservation",
      reservation_id: Number(reservationId || 0),
    }),
    [reservationId],
  );

  const handleCancel = async () => {
    const publicApiUrl = process.env.EXPO_PUBLIC_API_URL;

    if (!publicApiUrl) {
      setResult(
        JSON.stringify(
          {
            ok: true,
            reservation: {
              id: Number(reservationId || 1),
              status: "cancelled",
              customer_name: customerName || "Amina",
              resource_name: "Salle Informatique 2",
              start_time: "2026-06-20 10:00",
            },
            ai_message: `Reservation cancelled for ${customerName || "Amina"}.`,
            demo_payload: demoPayload,
          },
          null,
          2,
        ),
      );
      return;
    }

    try {
      const response = await fetch(publicApiUrl, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(demoPayload),
      });
      const payload = await response.json();
      setResult(JSON.stringify(payload, null, 2));
    } catch (error) {
      setResult(`Erreur: ${error.message}`);
    }
  };

  return (
    <SafeAreaView style={styles.safeArea}>
      <StatusBar barStyle="dark-content" />
      <ScrollView contentContainerStyle={styles.container}>
        <View style={styles.hero}>
          <Text style={styles.kicker}>Expo Mobile Demo</Text>
          <Text style={styles.title}>Annuler une reservation depuis le mobile.</Text>
          <Text style={styles.subtitle}>
            Version simple pour la presentation: formulaire local, puis connexion
            possible vers Supabase ou votre backend C.
          </Text>
        </View>

        <View style={styles.card}>
          <Text style={styles.label}>Identifiant reservation</Text>
          <TextInput
            value={reservationId}
            onChangeText={setReservationId}
            keyboardType="numeric"
            placeholder="1"
            style={styles.input}
          />

          <Text style={styles.label}>Nom du client</Text>
          <TextInput
            value={customerName}
            onChangeText={setCustomerName}
            placeholder="Amina"
            style={styles.input}
          />

          <TouchableOpacity style={styles.button} onPress={handleCancel}>
            <Text style={styles.buttonText}>Annuler la reservation</Text>
          </TouchableOpacity>
        </View>

        <View style={styles.outputCard}>
          <Text style={styles.outputLabel}>Resultat</Text>
          <Text style={styles.output}>{result}</Text>
        </View>
      </ScrollView>
    </SafeAreaView>
  );
}

const styles = StyleSheet.create({
  safeArea: {
    flex: 1,
    backgroundColor: "#f4efe6",
  },
  container: {
    padding: 20,
    gap: 18,
  },
  hero: {
    backgroundColor: "#fff8ef",
    borderRadius: 24,
    padding: 20,
    borderWidth: 1,
    borderColor: "rgba(77, 57, 42, 0.14)",
  },
  kicker: {
    color: "#8a4314",
    fontWeight: "800",
    letterSpacing: 1,
    textTransform: "uppercase",
  },
  title: {
    fontSize: 34,
    lineHeight: 38,
    fontWeight: "900",
    color: "#1f1a17",
    marginTop: 10,
  },
  subtitle: {
    marginTop: 12,
    color: "#6f6257",
    lineHeight: 22,
  },
  card: {
    backgroundColor: "rgba(255,255,255,0.8)",
    borderRadius: 24,
    padding: 18,
    borderWidth: 1,
    borderColor: "rgba(77, 57, 42, 0.14)",
  },
  label: {
    fontWeight: "800",
    color: "#1f1a17",
    marginBottom: 8,
    marginTop: 14,
  },
  input: {
    borderRadius: 16,
    borderWidth: 1,
    borderColor: "rgba(77, 57, 42, 0.16)",
    paddingHorizontal: 14,
    paddingVertical: 12,
    backgroundColor: "white",
  },
  button: {
    marginTop: 18,
    borderRadius: 16,
    backgroundColor: "#c96b2c",
    paddingVertical: 14,
    alignItems: "center",
  },
  buttonText: {
    color: "white",
    fontWeight: "900",
  },
  outputCard: {
    backgroundColor: "rgba(31, 26, 23, 0.05)",
    borderRadius: 24,
    padding: 18,
  },
  outputLabel: {
    color: "#6f6257",
    fontSize: 12,
    textTransform: "uppercase",
    letterSpacing: 1,
    marginBottom: 10,
  },
  output: {
    color: "#1f1a17",
    fontFamily: "monospace",
    lineHeight: 20,
  },
});
