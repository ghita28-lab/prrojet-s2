const formPanel = document.getElementById("form-panel");
const form = document.getElementById("cancel-form");
const result = document.getElementById("result");
const statusMessage = document.getElementById("status-message");
const openFormButton = document.getElementById("open-form");
const resetViewButton = document.getElementById("reset-view");
const previewName = document.getElementById("preview-name");
const previewFirstName = document.getElementById("preview-first-name");
const previewSex = document.getElementById("preview-sex");
const previewDate = document.getElementById("preview-date");
const previewKind = document.getElementById("preview-kind");
const previewId = document.getElementById("preview-id");

const formFields = {
  lastName: document.getElementById("last-name"),
  firstName: document.getElementById("first-name"),
  sex: document.getElementById("sex"),
  reservationDate: document.getElementById("reservation-date"),
  reservationKind: document.getElementById("reservation-kind"),
  reservationId: document.getElementById("reservation-id"),
  phone: document.getElementById("phone"),
  email: document.getElementById("email"),
  cancelReason: document.getElementById("cancel-reason"),
};

function updatePreview() {
  previewName.textContent = formFields.lastName.value.trim() || "-";
  previewFirstName.textContent = formFields.firstName.value.trim() || "-";
  previewSex.textContent = formFields.sex.value || "-";
  previewDate.textContent = formFields.reservationDate.value || "-";
  previewKind.textContent = formFields.reservationKind.value || "-";
  previewId.textContent = formFields.reservationId.value || "-";
}

function showForm() {
  formPanel.classList.remove("hidden");
  formPanel.scrollIntoView({ behavior: "smooth", block: "start" });
}

function hideForm() {
  formPanel.classList.add("hidden");
  result.textContent = "Aucune action encore lancee.";
  statusMessage.textContent = "";
  statusMessage.className = "status-message";
}

function formatDemoResponse(id, name) {
  return JSON.stringify(
    {
      ok: true,
      reservation: {
        id,
        status: "cancelled",
        customer_name: name || "Amina",
        resource_name: "Salle Informatique 2",
        start_time: "2026-06-20 10:00",
      },
      ai_message: `Reservation cancelled for ${name || "Amina"}.`,
    },
    null,
    2,
  );
}

openFormButton.addEventListener("click", showForm);
resetViewButton.addEventListener("click", hideForm);

Object.values(formFields).forEach((field) => {
  field.addEventListener("input", updatePreview);
  field.addEventListener("change", updatePreview);
});

form.addEventListener("submit", async (event) => {
  event.preventDefault();

  const lastName = formFields.lastName.value.trim();
  const firstName = formFields.firstName.value.trim();
  const sex = formFields.sex.value;
  const reservationDate = formFields.reservationDate.value;
  const reservationKind = formFields.reservationKind.value;
  const reservationId = Number(formFields.reservationId.value);
  const phone = formFields.phone.value.trim();
  const email = formFields.email.value.trim();
  const cancelReason = formFields.cancelReason.value.trim();
  const customerName = `${firstName} ${lastName}`.trim();

  result.textContent = "Traitement de la demande...";
  statusMessage.textContent = "";
  statusMessage.className = "status-message";

  const publicApiUrl = window.PUBLIC_API_URL;
  if (!publicApiUrl) {
    statusMessage.textContent = "Réservation annulée avec succès.";
    statusMessage.classList.add("success");
    result.textContent = formatDemoResponse(reservationId, customerName);
    return;
  }

  try {
    const response = await fetch(publicApiUrl, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({
        action: "cancel_reservation",
        reservation_id: reservationId,
        last_name: lastName,
        first_name: firstName,
        sex,
        reservation_date: reservationDate,
        reservation_kind: reservationKind,
        phone,
        email,
        cancel_reason: cancelReason,
      }),
    });

    const payload = await response.json();
    statusMessage.textContent = "Réservation annulée avec succès.";
    statusMessage.classList.add("success");
    result.textContent = JSON.stringify(payload, null, 2);
  } catch (error) {
    statusMessage.textContent = "Une erreur est survenue pendant l'annulation.";
    statusMessage.classList.add("error");
    result.textContent = `Erreur de demo: ${error.message}`;
  }
});

updatePreview();
